/* SPDX-License-Identifier: MPL-2.0 */
/* SINE WALL's app. Left alone, the screen is the picture and nothing else: sixteen columns, a column lit by the sound that is in it,
 * the red line, the noise. A hand brings up what is under it.
 *   WHITE KEYS    the sixteen columns. For the sound in hand: this column on or off (it is yours then; HITS or TURN gives it back).
 *                 With the HUM in hand: the key it hums in. On TIDES: that bar, now
 *   SELECT        from sound to sound: HUM KICK CLICK BUZZ WALL PIP
 *   HOME ENV FX   the values of the sound in hand; again for the next page. LFO: what of it hangs on the red line (on HUM: the line itself)
 *   SEQ           TIDES: how slowly each sound comes and goes, drawn; again: how it comes apart, what changes; last, MOODS: white
 *                 keys 1 to 8 go to one now (from anywhere: hold SEQ and press one). GLO: tempo, room,
 *                 squeeze; again: what is changed
 *   ALGO          a bar on or back, so the tides go up and down by hand.   PRESET, OCT: another buzz. (In the sound
 *                 EIGHT MOODS, black key 6, PRESET is another mood)
 *   PLAY          the tides stay where they are; again: they go on. A sound a hand is on comes in by itself, for eight bars
 *   REC, held     BREAK: the kick is gone and all the rest comes in and apart. Whatever is turned meanwhile is only for now: let go,
 *                 and it is all back with the next beat (the idea is the Torso T-1's Temp)
 *   ARP           the sound in hand fades out, or in, over some bars.   EDIT: it alone
 *   BLACK KEYS    eleven sounds. Again: back to what was there before. SAVE, then a black key: kept there
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start.
 * The dials, the words, the speed of a spun knob: from sketches/gnomon/app.c. */
#define NP SK_DEEP
#define SPAN 64                          /* bars the tides' page shows at once */
#define NSOUND 11
#define SET_MAGIC 0x32574E53u            /* "SNW2" */
#define SET_MAGIC1 0x31574E53u           /* "SNW1": the black keys it came with went through the moods, or are from before there were any */

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

static volatile int16_t want[NP];        /* the main loop's values */
static volatile int16_t applied[NP];     /* what the audio side last sent the core */
static volatile uint8_t want_hand[NP];   /* a knob was turned to where its dial already was, against the mood */
static volatile uint32_t want_heard = (1u << SW_VOICES) - 1u, want_out;
static uint32_t applied_heard = (1u << SW_VOICES) - 1u, applied_out;
static volatile int32_t want_hold, want_break, want_place = -1, want_round = -1, want_mood = -1, want_loose;
static int32_t applied_break;
#define NQ 8u                            /* hits by hand on their way to the core: voice * 16 + column. 128 + voice: only that a hand is on it */
static volatile uint8_t q_hit[NQ];
static volatile uint32_t q_in, q_out;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

static struct {
    uint32_t magic;
    uint16_t used;                       /* bit k: black key k holds a sound */
    int16_t at;                          /* the sound it starts on */
    int16_t slot[NSOUND][NP];
} set;
#define NP0 103                          /* the values before there were moods: such a save is read, the rest is as the page has it */
#define SOUNDS1 5                        /* how many sounds it came with then */
#define SET0 (8 + 2 * NSOUND * NP0)

/* ------------------------------------------------------------------- pages --- */
enum { V_TIDES = SW_VOICES, V_ALL };
enum { S_HOME, S_ENV, S_LFO, S_FX, NSECT };
static const char *const VOICE[V_ALL + 1] = { "HUM", "KICK", "CLICK", "BUZZ", "WALL", "PIP", "TIDES", "ALL" };
static const char *const SECT[NSECT] = { "", " ENV", " LFO", " FX" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_LFO, B_FX };

typedef struct { uint8_t voice, sect; const char *name; struct { uint8_t p; const char *label; } k[4]; } page_t;
#define NONE { 0, 0 }
static const page_t PAGE[] = {
    { SW_HUM, S_HOME, "SOUND", { { H_LEVEL, "LEVEL" }, { H_FIFTH, "FIFTH" }, { H_OCT, "OCTAVE" }, { H_TUNE, "KEY" } } },
    { SW_HUM, S_ENV, "IN AND OUT", { { H_TIDE, "TIDE" }, { H_EBB, "EBB" }, { H_RISE, "RISE" }, { H_DUCK, "DUCK" } } },
    { SW_HUM, S_LFO, "THE LINE ITSELF", { { L_WAVES, "WAVES" }, { L_TRAVEL, "TRAVEL" }, { L_HEIGHT, "HEIGHT" }, { L_SHAPE, "SHAPE" } } },
    { SW_HUM, S_FX, "DIRT AND ROOM", { { H_DRIVE, "DRIVE" }, { H_BEAT, "BEAT" }, { H_ROOM, "ROOM" }, { H_BREATH, "BREATH" } } },
    { SW_KICK, S_HOME, "SOUND", { { K_CLICK, "CLICK" }, { K_TOP, "TOP" }, { K_LENGTH, "LENGTH" }, { K_LEVEL, "LEVEL" } } },
    { SW_KICK, S_HOME, "COLUMNS", { { K_HITS, "HITS" }, { K_TURN, "TURN" }, { K_GONE, "GONE" }, { K_EVERY, "EVERY" } } },
    { SW_KICK, S_ENV, "SHAPE", { { K_DROP, "DROP" }, { K_REST, "REST" }, { K_LENGTH, "LENGTH" }, { K_CLEN, "CLICK LEN" } } },
    { SW_KICK, S_LFO, "ON THE LINE", { { K_AT, "ON THE LINE" }, { K_BY, "HOW FAR" }, NONE, NONE } },
    { SW_KICK, S_FX, "DIRT AND ROOM", { { K_DRIVE, "DRIVE" }, { K_TONE, "CLICK TONE" }, { K_ROOM, "ROOM" }, { K_IN, "IN AT" } } },
    { SW_CLICK, S_HOME, "SOUND", { { T_HITS, "HITS" }, { T_TONE, "TONE" }, { T_LENGTH, "LENGTH" }, { T_LEVEL, "LEVEL" } } },
    { SW_CLICK, S_HOME, "COLUMNS", { { T_HITS, "HITS" }, { T_TURN, "TURN" }, { T_IN, "IN AT" }, { T_SPLIT, "SPLIT" } } },
    { SW_CLICK, S_ENV, "IN AND OUT", { { T_TIDE, "TIDE" }, { T_EBB, "EBB" }, { T_IN, "IN AT" }, { T_LENGTH, "LENGTH" } } },
    { SW_CLICK, S_LFO, "ON THE LINE", { { T_AT, "ON THE LINE" }, { T_BY, "HOW FAR" }, NONE, NONE } },
    { SW_CLICK, S_FX, "DIRT AND ROOM", { { T_SPREAD, "SPREAD" }, { T_ROOM, "ROOM" }, NONE, NONE } },
    { SW_BUZZ, S_HOME, "SOUND", { { Z_RING, "RING" }, { Z_TUNE, "TUNE" }, { Z_LENGTH, "LENGTH" }, { Z_LEVEL, "LEVEL" } } },
    { SW_BUZZ, S_HOME, "COLUMNS", { { Z_HITS, "HITS" }, { Z_TURN, "TURN" }, { Z_IN, "IN AT" }, { Z_STEP, "STEP" } } },
    { SW_BUZZ, S_ENV, "IN AND OUT", { { Z_TIDE, "TIDE" }, { Z_EBB, "EBB" }, { Z_IN, "IN AT" }, { Z_LENGTH, "LENGTH" } } },
    { SW_BUZZ, S_LFO, "ON THE LINE", { { Z_AT, "ON THE LINE" }, { Z_BY, "HOW FAR" }, NONE, NONE } },
    { SW_BUZZ, S_FX, "DIRT AND ROOM", { { Z_LOW, "LOW CUT" }, { Z_HOLD, "HOLD" }, { Z_SPREAD, "SPREAD" }, { Z_ROOM, "ROOM" } } },
    { SW_WALL, S_HOME, "SOUND", { { W_TONE, "TONE" }, { W_OPENS, "OPENS" }, { W_LENGTH, "LENGTH" }, { W_LEVEL, "LEVEL" } } },
    { SW_WALL, S_HOME, "COLUMNS", { { W_HITS, "HITS" }, { W_TURN, "TURN" }, { W_IN, "IN AT" }, { W_ACCENT, "ACCENT" } } },
    { SW_WALL, S_ENV, "IN AND OUT", { { W_TIDE, "TIDE" }, { W_EBB, "EBB" }, { W_IN, "IN AT" }, { W_LENGTH, "LENGTH" } } },
    { SW_WALL, S_LFO, "ON THE LINE", { { W_AT, "ON THE LINE" }, { W_BY, "HOW FAR" }, NONE, NONE } },
    { SW_WALL, S_FX, "DIRT AND ROOM", { { W_RES, "RESO" }, { W_ACCENT, "ACCENT" }, { W_WIDTH, "WIDTH" }, { W_ROOM, "ROOM" } } },
    { SW_PIP, S_HOME, "SOUND", { { I_RUN, "RUN" }, { I_TUNE, "TUNE" }, { I_LENGTH, "LENGTH" }, { I_LEVEL, "LEVEL" } } },
    { SW_PIP, S_HOME, "COLUMNS", { { I_EVERY, "EVERY" }, { I_IN, "IN AT" }, NONE, NONE } },
    { SW_PIP, S_ENV, "IN AND OUT", { { I_TIDE, "TIDE" }, { I_EBB, "EBB" }, { I_IN, "IN AT" }, { I_LENGTH, "LENGTH" } } },
    { SW_PIP, S_LFO, "ON THE LINE", { { I_AT, "ON THE LINE" }, { I_BY, "HOW FAR" }, NONE, NONE } },
    { SW_PIP, S_FX, "DIRT AND ROOM", { { I_ROOM, "ROOM" }, NONE, NONE, NONE } },
    { V_TIDES, S_HOME, "RATES", { { H_TIDE, "HUM" }, { Z_TIDE, "BUZZ" }, { W_TIDE, "WALL" }, { I_TIDE, "PIP" } } },
    { V_TIDES, S_HOME, "APART", { { R_MUTATE, "CHANGES" }, { R_CRUMBLE, "CRUMBLE" }, { R_CTIDE, "ITS TIDE" }, { R_SLIP, "SLIP" } } },
    { V_TIDES, S_HOME, "FADES", { { R_FILL, "FILL" }, { R_FADE, "ARP FADE" }, { K_GONE, "KICK GONE" }, { K_EVERY, "EVERY" } } },
    { V_TIDES, S_HOME, "MOODS", { { M_WHICH, "MOOD" }, { M_FAR, "HOW FAR" }, { M_EVERY, "LASTS" }, { M_CROSS, "CROSSING" } } },
    { V_ALL, S_HOME, "TEMPO", { { SW_TEMPO, "TEMPO" }, { R_MTIME, "ROOM TIME" }, { R_MTONE, "ROOM TONE" }, { R_SQUEEZE, "SQUEEZE" } } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define X0 8
#define RED RGB(255, 40, 60)

enum { SCR_PAGE, SCR_CHANGED, SCR_SAVE };

static struct {
    int32_t voice, sect, page, scr, list, home;   /* home: the sound to come back to from SEQ and GLO */
    uint32_t drawn_at, touched_at, turned_at, note_at, btn, keys, spun_at;
    int32_t turned, spun, mid;           /* the value being turned, or -1; for quick; the value a spin has stopped in the middle of */
    float speed, owed;
    int32_t at, was_at, live, alone;     /* the sound we are on; the one before; where the dials' red dots were drawn; EDIT */
    int16_t was[NP], temp[NP];           /* before a sound was brought back; before REC was held */
    uint32_t out;                        /* bit v: ARP has it out */
    uint8_t edited, was_edited, was_ok, temp_on, temp_edited, redraw, bare;   /* bare: the picture has the whole screen */
    float rgb[3], tint;                  /* the mood's colour, on its way; how much of it is in the ground */
    int32_t from[4];                     /* where SEQ was pressed: a white key with it goes back there */
    char note[34];
    uint32_t nz;
} ui;

static int hold_in(int p, int v) { return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v; }

void app_init(void)
{
    int k, p, n = plat_store_size(OBJ_SETTINGS);
    int ok = (n == (int)sizeof set || n == SET0) && plat_store_load(OBJ_SETTINGS, &set, (uint32_t)n) == n && (set.magic == SET_MAGIC || set.magic == SET_MAGIC1);
    if (ok && n == SET0) {               /* the slots were shorter: from the last one down, each to its place */
        int16_t *s = &set.slot[0][0];
        for (k = NSOUND - 1; k >= 0; k--)
            for (p = NP - 1; p >= 0; p--)
                *(volatile int16_t *)&s[k * NP + p] = p < NP0 ? s[k * NP0 + p] : (int16_t)SK_PAR[p].def;
    }
    if (ok && set.magic == SET_MAGIC1)
        for (k = 0; k < SOUNDS1; k++)
            if (!set.slot[k][M_WHICH])
                set.slot[k][M_WHICH] = 1;
    set.magic = SET_MAGIC;
    if (!ok) {
        set.used = 0;
        set.at = 0;
    }
    for (k = 0; k < NSOUND; k++) {
        if (!(set.used >> k & 1u))
            for (p = 0; p < NP; p++)
                set.slot[k][p] = (int16_t)sw_sound(k, p);
        if (k < SW_SOUNDS)
            set.used |= (uint16_t)(1u << k);
        for (p = 0; p < NP; p++)
            set.slot[k][p] = (int16_t)hold_in(p, set.slot[k][p]);
    }
    if (set.at < 0 || set.at >= NSOUND || !(set.used >> set.at & 1u))
        set.at = 0;
    sk_init(&core, 1u, sk_mem);
    for (p = 0; p < NP; p++) {
        want[p] = applied[p] = set.slot[set.at][p];
        sk_deep(&core, p, applied[p]);
    }
    sw_loose(&core);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int32_t w;
    int p;
    for (p = 0; p < NP; p++) {
        int16_t x = want[p];
        if (x != applied[p]) {
            applied[p] = x;
            sk_deep(&core, p, x);
        }
        if (want_hand[p]) {
            want_hand[p] = 0;
            sw_grab(&core, p);
        }
    }
    if (want_loose) {
        sw_loose(&core);
        want_loose = 0;
    }
    if (want_heard != applied_heard)
        sw_heard(&core, applied_heard = want_heard);
    if (want_out != applied_out)
        sw_fade(&core, applied_out = want_out);
    sw_hold(&core, want_hold);
    if (want_break != applied_break)
        sw_break(&core, applied_break = want_break);
    if ((w = want_place) >= 0) {
        sw_jump(&core, w);
        want_place = -1;
    }
    if ((w = want_round) >= 0) {
        sw_round(&core, w);
        want_round = -1;
    }
    if ((w = want_mood) >= 0) {
        sw_mood_go(&core, w);
        want_mood = -1;
    }
    while (q_out != q_in) {
        uint8_t h = q_hit[q_out % NQ];
        q_out++;
        if (h & 128u)
            sw_touch(&core, h & 15);
        else
            sw_strike(&core, h >> 4, h & 15);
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

static char *put_name(char *b, int p)    /* "kick.click-tone": KICK CLICK TONE */
{
    const char *s;
    for (s = SK_PAR[p].name; *s; s++)
        *b++ = *s == '.' || *s == '-' ? ' ' : *s >= 'a' && *s <= 'z' ? (char)(*s - 32) : *s;
    *b = 0;
    return b;
}

static char *put_label(char *b, int p)
{
    int i, k;
    for (i = 0; i < NPAGE; i++)
        for (k = 0; k < 4; k++)
            if (PAGE[i].k[k].label && PAGE[i].k[k].p == p)
                return put_s(b, PAGE[i].k[k].label);
    return b;
}

static int part_at(int p)                /* the voice whose line-to this is, or -1 */
{
    int v;
    for (v = SW_KICK; v < SW_VOICES; v++)
        if (SW_PART[v].at == p)
            return v;
    return -1;
}

static char *put_value(char *b, int p, int v)
{
    static const char *const SHAPE[LS_SHAPES] = { "SINE", "TRI", "RAMP", "STEP", "JAGGED" };
    static const char *const CHANGES[MU_KINDS] = { "NOTHING", "TURN", "+ HITS", "+ RING", "+ KEY" };
    int i, a = part_at(p);
    if (a >= 0)
        return put_label(b, sw_target(a, v));
    if (p == L_SHAPE)
        return put_s(b, SHAPE[v]);
    if (p == R_MUTATE)
        return put_s(b, CHANGES[v]);
    if (p == M_WHICH)
        return put_s(b, v ? SW_MOOD[v - 1] : "ALL");
    for (a = SW_KICK; a < SW_VOICES; a++)
        if (SW_PART[a].own == p) {
            for (i = 0; i < SW_COLS; i++)
                *b++ = v >> i & 1 ? 'X' : '-';
            *b = 0;
            return b;
        }
    b = put_n(b, v, SK_PAR[p].dec);
    if (SK_PAR[p].unit[0] == '/')
        return b;
    return SK_PAR[p].unit[0] ? put_s(put_s(b, " "), SK_PAR[p].unit) : b;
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
    put_s(put_s(ui.note, a), b);         /* (33 letters at most) */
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

/* ------------------------------------------------------------------- hands --- */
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

static void hear(void)
{
    want_heard = ui.alone ? 1u << ui.home : (1u << SW_VOICES) - 1u;
    want_out = ui.alone ? 0u : ui.out;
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
    if (voice < SW_VOICES)
        ui.home = voice;
    hear();
    put_s(put_s(t, VOICE[voice]), SECT[sect]);
    app_say(t, "");
}

static void swap_was(void)
{
    int p, at = ui.at, ed = ui.edited;
    for (p = 0; p < NP; p++) {
        int16_t v = want[p];
        want[p] = ui.was[p];
        ui.was[p] = v;
    }
    ui.at = ui.was_at;
    want_loose = 1;
    ui.edited = ui.was_edited;
    ui.was_at = at;
    ui.was_edited = (uint8_t)ed;
}

static void recall(int k)
{
    int p;
    if (!(set.used >> k & 1u)) {
        note_n("NOTHING YET ON BLACK KEY ", k + 1);
        return;
    }
    if (k == ui.at && !ui.edited && ui.was_ok) {
        swap_was();
        note(ui.edited ? "BACK TO YOURS" : "BACK TO THE ONE BEFORE", "");
        return;
    }
    for (p = 0; p < NP; p++) {
        ui.was[p] = want[p];
        want[p] = set.slot[k][p];
    }
    want_loose = 1;
    ui.was_at = ui.at;
    ui.was_edited = ui.edited;
    ui.was_ok = 1;
    ui.at = k;
    ui.edited = 0;
    if (k < SW_SOUNDS)
        note(SW_SOUND[k], "");
    else
        note_n("SOUND ", k + 1);
}

static void keep(int k)
{
    int p;
    for (p = 0; p < NP; p++)
        set.slot[k][p] = want[p];
    set.used |= (uint16_t)(1u << k);
    set.at = (int16_t)k;
    ui.at = k;
    ui.edited = 0;
    ui.scr = SCR_PAGE;
    note_n(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "KEPT ON BLACK KEY " : "NOT SAVED: BLACK KEY ", k + 1);
}

static void send(uint32_t h)
{
    if (q_in - q_out < NQ) {
        *(volatile uint8_t *)&q_hit[q_in % NQ] = (uint8_t)h;
        q_in++;
    }
}

/* the columns a voice hits, as wanted now: the audio side may not have the last press yet */
static uint32_t columns(int v)
{
    int own = want[SW_PART[v].own];
    return own ? (uint32_t)own & 0xFFFFu : !want[SW_PART[v].hits] ? 0u : sw_mask(&core, v);
}

static void mood(int m)                  /* there now, in one step: a white key, PRESET, or the page around the emulator */
{
    m = (m % SW_MOODS + SW_MOODS) % SW_MOODS;
    if (want[M_WHICH]) {                 /* it stays in one: then in this one */
        want[M_WHICH] = (int16_t)(m + 1);
        ui.edited = 1;
    } else
        want_mood = m;
    if (!want[M_FAR])
        want[M_FAR] = SK_PAR[M_FAR].def;
    note("MOOD: ", SW_MOOD[m]);
}

static int mood_now(void) { return want_mood >= 0 ? want_mood : want[M_WHICH] ? want[M_WHICH] - 1 : sw_mood(&core); }
static int on_moods(void) { return ui.voice == V_TIDES && ui.page == 3; }

#ifndef SCENE                            /* (FLIP holds three toys: none of them speaks for the page) */
/* for a page around the emulator: how many moods, their names, the one it is in or on its way to (from 0), and: go there now */
#ifdef __wasm__
#define WEB(name) [[clang::export_name(name)]]
#else
#define WEB(name)
#endif
WEB("web_moods") int web_moods(void);
WEB("web_mood_name") const char *web_mood_name(int m);
WEB("web_mood") int web_mood(void);
WEB("web_mood_go") void web_mood_go(int m);
int web_moods(void) { return SW_MOODS; }
const char *web_mood_name(int m) { return m >= 0 && m < SW_MOODS ? SW_MOOD[m] : ""; }
int web_mood(void) { return mood_now(); }
void web_mood_go(int m)
{
    if (m >= 0 && m < SW_MOODS)
        mood(m);
}
#endif

static void column(int k)                /* a white key */
{
    static const uint8_t WHITE[SW_COLS] = PLAT_WHITE_KEYS;
    int v = ui.home;
    uint32_t m;
    if (on_moods() || (ui.btn >> B_SEQ & 1u)) {
        if (k < SW_MOODS)
            mood(k);
        else
            note("KEYS 1 TO 8 ARE THE MOODS", "");
        if (ui.btn >> B_SEQ & 1u) {
            ui.voice = ui.from[0];
            ui.sect = ui.from[1];
            ui.page = ui.from[2];
            ui.scr = ui.from[3];
        }
        return;
    }
    if (ui.voice == V_TIDES) {
        want_place = core.place / SPAN * SPAN + k * (SPAN / SW_COLS);
        note_n("BAR ", want_place + 1);
        return;
    }
    ui.edited = 1;
    ui.redraw = 1;
    if (v == SW_HUM) {                   /* the note on the key: the third is A, as it was */
        int st = WHITE[k] - 4;
        want[H_TUNE] = (int16_t)(st > 12 ? st - 12 : st);
        ui.turned = H_TUNE;
        ui.turned_at = plat_ms();
        send(128u + SW_HUM);
        return;
    }
    m = columns(v) ^ 1u << k;
    want[SW_PART[v].own] = (int16_t)(uint16_t)m;
    if (!m)
        want[SW_PART[v].hits] = 0;
    if (m >> k & 1u)                     /* heard at once */
        send((uint32_t)(v << 4 | k));
    app_say(VOICE[v], m >> k & 1u ? "COLUMN ON" : "COLUMN OFF");
}

static int changed(void)
{
    int p, n = 0;
    for (p = 0; p < NP; p++)
        n += want[p] != SK_PAR[p].def;
    return n;
}
#define LIST 9
static int lists(void) { return (changed() + LIST - 1) / LIST; }

static void let_go(void)                 /* REC: all as it was before it was held */
{
    int p;
    for (p = 0; p < NP; p++)
        want[p] = ui.temp[p];
    want_break = 0;                      /* (after them: the core then knows whose each value was) */
    ui.edited = ui.temp_edited;
    ui.temp_on = 0;
    ui.turned = -1;
    ui.redraw = 1;
}

static void other_round(int d)
{
    int32_t r = core.round + (d > 0 ? 1 : -1);
    want_round = r < 0 ? 0 : r;
    note_n("BUZZ ", (r < 0 ? 0 : r) + 1);
}

static void button(int b)
{
    int k, n, p;
    for (k = 0; k < NSECT; k++)
        if (SECT_BTN[k] == b) {
            (void)page_at(ui.home, k, 0, &n);
            go(ui.home, k, n && ui.scr == SCR_PAGE && ui.voice < SW_VOICES && ui.sect == k ? (ui.page + 1) % n : 0);
            return;
        }
    ui.redraw = 1;
    switch (b) {
    case B_SEL: go(ui.voice >= SW_VOICES ? ui.home : (ui.voice + 1) % SW_VOICES, ui.voice >= SW_VOICES ? S_HOME : ui.sect, 0); break;
    case B_SEQ:
        ui.from[0] = ui.voice;
        ui.from[1] = ui.sect;
        ui.from[2] = ui.page;
        ui.from[3] = ui.scr;
        go(V_TIDES, S_HOME, ui.voice == V_TIDES && ui.scr == SCR_PAGE ? (ui.page + 1) % 4 : 0);
        break;
    case B_GLO:
        if (ui.voice != V_ALL || ui.scr == SCR_SAVE)
            go(V_ALL, S_HOME, 0);
        else {
            ui.list = ui.scr == SCR_CHANGED ? ui.list + 1 : 0;
            ui.scr = ui.scr == SCR_CHANGED && ui.list >= lists() ? SCR_PAGE : SCR_CHANGED;
        }
        break;
    case B_EDIT:
        ui.alone = !ui.alone;
        send(128u + (uint32_t)ui.home);
        hear();
        note(ui.alone ? VOICE[ui.home] : "ALL OF THEM", ui.alone ? " ALONE" : "");
        break;
    case B_ARP:
        ui.out ^= 1u << ui.home;
        ui.alone = 0;
        hear();
        note(VOICE[ui.home], ui.out >> ui.home & 1u ? " GOES OUT" : " COMES IN");
        break;
    case B_SAVE: ui.scr = ui.scr == SCR_SAVE ? SCR_PAGE : SCR_SAVE; break;
    case B_PLAY:
        want_hold = !want_hold;
        note(want_hold ? "HELD: THE TIDES STAY HERE" : "THE TIDES GO ON", "");
        break;
    case B_REC:
        for (p = 0; p < NP; p++)
            ui.temp[p] = want[p];
        ui.temp_edited = ui.edited;
        ui.temp_on = 1;
        want_break = 1;
        break;
    case B_OCTDN: other_round(-1); break;
    case B_OCTUP: other_round(1); break;
    default: break;
    }
}

/* e clicks as steps: a slow hand gets one for one, a fast one up to its whole range in 36 clicks (sketches/gnomon/app.c says how
 * this was tuned) */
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
        v = sw_step(p, v, 1);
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

static int heard_as(int p)               /* the value as the mood has it now; the dial's own if none bends it */
{
    float x = core.eff[p];
    int v = (int)(x < 0.0f ? x - 0.5f : x + 0.5f);
    return sw_bends(p) && want[p] == applied[p] && !want_hand[p] ? hold_in(p, v) : want[p];
}

static void turn(int k, int32_t e)
{
    int at = page_at(ui.voice, ui.sect, ui.page, 0), p, v, i, was;
    char t[48], u[32];
    if (at < 0 || !PAGE[at].k[k].label) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    p = PAGE[at].k[k].p;
    if (p == ui.spun && plat_ms() - ui.spun_at > 150u)
        ui.mid = 0;
    was = heard_as(p);                   /* a hand takes a value where the mood has it, not where it left the dial */
    v = sw_step(p, was, quick(p, e));
    if (p == ui.mid && !was)
        return;                          /* still the spin that stopped in the middle */
    ui.mid = 0;
    if (SK_PAR[p].lo < 0 && ((v < 0 && was > 0) || (v > 0 && was < 0)))
        v = 0, ui.mid = p;               /* a spin stops in the middle, until the hand rests */
    ui.scr = SCR_PAGE;
    ui.turned = p;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    for (i = SW_KICK; i < SW_VOICES; i++)
        if ((SW_PART[i].hits == p || SW_PART[i].turn == p) && want[SW_PART[i].own]) {
            want[SW_PART[i].own] = 0;    /* the hand's columns go back to the machine */
            note("THE MACHINE'S COLUMNS AGAIN", "");
        }
    if (v == was)
        return;
    if (v == want[p])
        want_hand[p] = 1;
    want[p] = (int16_t)v;
    ui.edited = 1;
    if (sw_voice_of(p) >= 0 && ui.voice != V_TIDES)
        send(128u + (uint32_t)sw_voice_of(p));   /* what is turned is heard, whatever the tide */
    put_name(t, p);
    put_value(u, p, v);
    app_say(t, u);
}

static void lights(void)
{
    static const uint8_t WHITE[SW_COLS] = PLAT_WHITE_KEYS, BLACK[NSOUND] = PLAT_BLACK_KEYS;
    uint32_t lit = 0, keys = 0, dim = 0, m = ui.home != SW_HUM && ui.voice != V_TIDES ? columns(ui.home) : 0u;
    int k;
    if (shown_step >= 0 && shown_step % 4 == 0)
        lit |= 1u << B_PLAY;
    if (want_hold)
        lit |= 1u << B_PLAY;
    if (ui.temp_on)
        lit |= 1u << B_REC;
    lit |= 1u << (ui.scr == SCR_SAVE ? B_SAVE : ui.voice == V_ALL ? B_GLO : ui.voice == V_TIDES ? B_SEQ : SECT_BTN[ui.sect]);
    if (ui.alone)
        lit |= 1u << B_EDIT;
    if (ui.out >> ui.home & 1u)
        lit |= 1u << B_ARP;
    for (k = 0; k < SW_COLS; k++) {      /* the bars cross the keys as they cross the screen */
        if (core.glow[SW_BUZZ][k] > 0.3f || (ui.home != SW_HUM && core.glow[ui.home][k] > 0.3f) ||
            (on_moods() ? k == mood_now() : ui.voice == V_TIDES && core.place % SPAN * SW_COLS / SPAN == k))
            keys |= 1u << WHITE[k];
        if (m >> k & 1u || (on_moods() && k < SW_MOODS))
            dim |= 1u << WHITE[k];
    }
    for (k = 0; k < NSOUND; k++) {
        if (k == ui.at)
            keys |= 1u << BLACK[k];
        else if (set.used >> k & 1u)
            dim |= 1u << BLACK[k];
    }
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const uint8_t WHITE[SW_COLS] = PLAT_WHITE_KEYS, BLACK[NSOUND] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys, now = plat_ms();
    int32_t e;
    int k, any = hit || down;
    if (ui.temp_on && !(btn >> B_REC & 1u))
        let_go();
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    if ((e = plat_enc(EN_SELECT)) != 0) {
        int v = ui.voice >= SW_VOICES ? ui.home : ui.voice + (e > 0 ? 1 : -1);
        go(v < 0 ? 0 : v >= SW_VOICES ? SW_VOICES - 1 : v, ui.voice >= SW_VOICES ? S_HOME : ui.sect, 0);
        any = 1;
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        int32_t from = want_place >= 0 ? want_place : core.place, to = from + e;
        want_place = to < 0 ? 0 : to;
        note_n("BAR ", want_place + 1);
        any = 1;
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        if (want[M_WHICH] && !on_moods())
            other_round(e);
        else
            mood(mood_now() + (e > 0 ? 1 : -1));
        any = 1;
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0) {
            turn(k, e);
            any = 1;
        }
    for (k = 0; k < SW_COLS; k++)
        if (down >> WHITE[k] & 1u)
            column(k);
    for (k = 0; k < NSOUND; k++)
        if (down >> BLACK[k] & 1u) {
            if (ui.scr == SCR_SAVE)
                keep(k);
            else
                recall(k);
        }
    if (any || ui.temp_on) {
        ui.touched_at = now;
        if (ui.bare)
            ui.redraw = 1;
        ui.bare = 0;
    }
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
static uint16_t grey(float g)
{
    int v = (int)(255.0f * p_clamp(g, 0.0f, 1.0f));
    return RGB(v, v, v);
}

static const uint8_t HUE[SW_MOODS][3] = {     /* the line's, by mood. All warm or dull: a cold bright one is hard on the eyes here */
    { 255, 40, 60 }, { 126, 84, 214 }, { 232, 222, 200 }, { 255, 168, 60 }, { 255, 92, 20 }, { 122, 150, 172 }, { 176, 84, 104 }, { 255, 156, 126 },
};

static uint16_t hue(float g)             /* the line's colour, as bright as g */
{
    g = p_clamp(g, 0.0f, 1.0f);
    return RGB((int)(g * ui.rgb[0]), (int)(g * ui.rgb[1]), (int)(g * ui.rgb[2]));
}

static uint16_t dark(float g)            /* the ground: grey, with a little of the mood in it. In THE WALL: none */
{
    float tint = ui.tint;
    int r = (int)(255.0f * g + tint * ui.rgb[0]), n = (int)(255.0f * g + tint * ui.rgb[1]), b = (int)(255.0f * g + tint * ui.rgb[2]);
    return RGB(r, n, b);
}

/* a pitch as a height, 0 at the foot: 100 Hz to 12.8 kHz, an octave as tall everywhere */
static float tall(float hz)
{
    float n = 0.0f;
    while (hz > 200.0f && n < 7.0f) { hz *= 0.5f; n += 1.0f; }
    return p_clamp((n + (hz - 100.0f) * 0.01f) * (1.0f / 7.0f), 0.0f, 1.0f);
}

/* rows y .. y + h moved sideways, round the edge */
static void tear(int32_t y, int32_t h, int32_t dx)
{
    static uint16_t row[240];
    int32_t i;
    dx = ((dx % 240) + 240) % 240;
    for (; h > 0; h--, y++) {
        uint16_t *r;
        if (y < 0 || y >= (int32_t)cv_h)
            continue;
        r = cv_px + y * 240;
        for (i = 0; i < 240; i++)
            *(volatile uint16_t *)&row[i] = r[i];
        for (i = 0; i < 240; i++) {
            int32_t j = i + dx;
            *(volatile uint16_t *)&r[j < 240 ? j : j - 240] = row[i];
        }
    }
}

/* the noise where it is: grains in a band. A low sound has wide ones */
static void grains(int32_t y, int32_t h, float much, float hz, float g)
{
    int32_t n = (int32_t)(240.0f * (float)h * 0.22f * p_clamp(much, 0.0f, 1.2f)), w = (int32_t)(1500.0f / (hz + 60.0f)) + 1;
    uint16_t c = grey(g);
    n = n / w + 1;
    while (n-- > 0) {
        uint32_t z = ui.nz = ui.nz * 1664525u + 1013904223u;
        cv_rect((int32_t)((z >> 16) * 240u >> 16), y + (int32_t)(((z & 0xFFFFu) >> 2) * (uint32_t)h >> 14), w, 1, c);
    }
}

/* one bar: as wide as the hit is long, as bright as it is loud now. Its stripes are its wave, 22 ms of it from the top down:
 * RING changes them. When it is loudest it is white */
static void bar(const sw_hit *h, int col, float g, int32_t hh)
{
    int32_t x = 15 * col + (int32_t)(15.0f * h->x), w = 1 + (int32_t)(10.0f * h->len), y;
    uint32_t a = p_hz(h->a * 970.0f / (float)hh), b = p_hz(h->a * h->b * 970.0f / (float)hh), pa = 0, pb = 0;   /* 970 samples: 22 ms */
    g = p_clamp(g, 0.0f, 1.0f);
    for (y = 0; y < hh; y += 2) {
        float v = p_sin(pb);
        v = pa < 0x80000000u ? v : -v;
        v = 0.5f + 0.5f * v;
        cv_rect(x, y, w, 2, grey(g * (v + (1.0f - v) * g * g)));
        pa += 2u * a;
        pb += 2u * b;
    }
}

static int32_t line_y(float x, int32_t hh) { return (int32_t)((float)hh * (0.5f - 0.2f * sw_line(&core, x))); }

static void draw_picture(int32_t top, int32_t hh)
{
    float kick = 0.0f, hum = p_clamp(core.hum_now * 4.4f, 0.0f, 1.3f), g, cr = core.crumble;
    int32_t x, y, last;
    int i, v = ui.home, hung = v != SW_HUM && (want[SW_PART[v].by] || (v == SW_BUZZ && !want[Z_AT] && core.m_grip != 0.0f));
    uint32_t m;
    for (i = 0; i < SW_COLS; i++)
        kick = core.glow[SW_KICK][i] > kick ? core.glow[SW_KICK][i] : kick;
    kick = p_clamp(kick, 0.0f, 1.0f);
    m = (uint32_t)mood_now();
    for (i = 0; i < 3; i++)              /* a mood's colour comes over some four seconds */
        ui.rgb[i] += ((float)HUE[m][i] - ui.rgb[i]) * (ui.rgb[0] + ui.rgb[1] > 0.0f ? 0.025f : 1.0f);
    ui.tint += ((m ? 0.06f : 0.0f) - ui.tint) * 0.025f;
    cv_begin(240, (uint32_t)hh, dark(0.13f * kick));   /* the kick lifts the dark */
    for (i = 0; i < SW_COLS; i++)
        cv_rect(15 * i, 0, 1, hh, dark(0.09f + 0.13f * kick));
    for (i = 0; i < SW_COLS; i++)
        if ((g = core.glow[SW_WALL][i]) > 0.03f)
            grains(i * hh / 16, hh / 16 + 1, g, core.hit[SW_WALL][i].a, 0.35f + 0.65f * g);
    for (i = 0; i < SW_COLS; i++)
        if ((g = core.glow[SW_BUZZ][i]) > 0.03f)
            bar(&core.hit[SW_BUZZ][i], i, g, hh);
    for (i = 0; i < SW_COLS; i++) {
        const sw_hit *h = &core.hit[SW_CLICK][i];
        if ((g = core.glow[SW_CLICK][i]) > 0.05f)
            cv_rect(15 * i + 4 + (int32_t)(15.0f * h->x), 3 + (int32_t)(0.25f * (float)hh * (1.0f - tall(h->a))), 7, 5, grey(0.3f + g));
        if ((g = core.glow[SW_PIP][i]) > 0.05f)
            cv_rect(0, (int32_t)((float)(hh - 8) * (1.0f - tall(core.hit[SW_PIP][i].a))) + 4, 240, 1, hue(0.2f + g));
        if ((g = core.glow[SW_KICK][i]) > 0.25f)
            cv_rect(15 * i, hh - 16, 14, 8, grey(g));
    }
    /* the line: as bright as the hum is loud */
    last = line_y(0.0f, hh);
    for (x = 0; x < 240; x++) {
        y = line_y((float)x * (1.0f / 240.0f), hh);
        cv_rect(x, y < last ? y : last, 1, (y < last ? last - y : y - last) + (hum > 0.95f ? 2 : 1), hue(0.22f + 0.6f * hum));
        last = y;
    }
    if (hung)                            /* where the sound in hand is on it: each hit's crossing */
        for (i = 0; i < SW_COLS; i++)
            if ((g = core.glow[v][i]) > 0.08f) {
                y = line_y(((float)i + 0.5f) * (1.0f / 16.0f), hh);
                cv_rect(15 * i + 1, y - 2, 13, 5, hue(0.4f + g));
            }
    if (cr > 0.0f || kick > 0.8f) {      /* it tears */
        int n = 1 + (int)(9.0f * cr * (0.3f + 0.7f * kick));
        while (n-- > 0) {
            uint32_t z = ui.nz = ui.nz * 1664525u + 1013904223u;
            int32_t far = 3 + (int32_t)(34.0f * cr);
            tear((int32_t)((z >> 16) * (uint32_t)hh >> 16), 2 + (int32_t)((z >> 8 & 0xFFu) * (uint32_t)hh >> 12), (int32_t)((z & 0xFFu) * (uint32_t)(2 * far) >> 8) - far);
        }
    }
    if (!ui.bare && ui.voice != V_TIDES && v != SW_HUM)   /* the columns of the sound in hand, over the keys that have them */
        for (m = columns(v), i = 0; i < SW_COLS; i++)
            cv_rect(15 * i + 2, hh - 8, 12, 3, m >> i & 1u ? (want[SW_PART[v].own] ? C_WHITE : C_GRAY) : C_LINE);
    /* along the foot: how far in the buzz is, for the bars around now */
    cv_rect(0, hh - 3, 240, 3, C_BLACK);
    for (x = 0; x < SPAN; x++)
        cv_rect(240 * x / SPAN, hh - 2, 3, 1, grey(0.12f + 0.6f * sw_tide(&core, SW_BUZZ, (float)(core.place / SPAN * SPAN + x))));
    x = (core.place % SPAN * 16 + (int32_t)core.s) * 240 / (16 * SPAN);
    cv_rect(x - 1, hh - 3, 3, 3, want_hold ? RED : C_WHITE);
    cv_blit(0, (uint32_t)top);
    ui.drawn_at = plat_ms();
}

/* the tides, one over the other: how far in each sound is, bar by bar, over 64 of them. White keys: every fourth */
static void draw_tides(int32_t top, int32_t hh)
{
    static const uint8_t WHO[4] = { SW_WALL, SW_HUM, SW_BUZZ, SW_PIP };
    static const uint16_t LINE[4] = { RGB(105, 105, 115), RED, RGB(255, 255, 255), RGB(255, 150, 160) };
    int32_t first = core.place / SPAN * SPAN, now = (core.place % SPAN * 16 + (int32_t)core.s) * 240 / (16 * SPAN), x, y, last, h = hh - 14;
    char t[16];
    int k;
    cv_begin(240, (uint32_t)hh, C_BLACK);
    for (k = 0; k < SW_COLS; k++) {
        cv_rect(15 * k, 0, 1, h + 4, C_LINE);
        if (!(k & 3)) {
            put_n(t, first + k * (SPAN / SW_COLS) + 1, 0);
            cv_text(15 * k + 2, hh - 11, &FONT_T, t, C_GRAY);
        }
    }
    for (k = 0; k < 4; k++) {
        int v = WHO[k];
        for (last = -1, x = 0; x < 240; x++) {
            y = 3 + (int32_t)((float)(h - 4) * (1.0f - sw_tide(&core, v, (float)first + (float)x * ((float)SPAN / 240.0f))));
            if (v == SW_WALL)            /* the wall is a body, not a line */
                for (last = y + (x & 1); last < h; last += 2)
                    cv_rect(x, last, 1, 1, RGB(45, 45, 52));
            last = last < 0 || v == SW_WALL ? y : last;
            cv_rect(x, y < last ? y : last, 1, (y < last ? last - y : y - last) + 1 + (v == SW_BUZZ), LINE[k]);
            last = y;
        }
    }
    cv_rect(now, 0, 1, h, want_hold ? RED : C_AMB);
    for (k = 0; k < 4; k++) {            /* where each really is now: a hand, ARP or REC moves it off its line */
        y = 3 + (int32_t)((float)(h - 4) * (1.0f - core.tide[WHO[k]] * core.out[WHO[k]]));
        cv_rect(now - 3, y - 3, 7, 7, C_BLACK);
        cv_rect(now - 2, y - 2, 5, 5, LINE[k]);
    }
    cv_blit(0, (uint32_t)top);
    ui.drawn_at = plat_ms();
}

/* the eight moods, on the white keys that go there; the one it is in, and the one after with its bar */
static void draw_moods(int32_t top, int32_t hh)
{
    char t[40], *b;
    int m = mood_now(), bar = 0, next = sw_mood_next(&core, &bar), i;
    cv_begin(240, (uint32_t)hh, C_BLACK);
    for (i = 0; i < SW_MOODS; i++) {
        int32_t x = X0 + 114 * (i / 4), y = 3 + 19 * (i % 4);
        const uint8_t *c = HUE[i];
        if (i == m)
            cv_rect(x - 2, y - 1, 110, 18, RGB(c[0], c[1], c[2]));
        else
            cv_rect(x, y + 5, 6, 6, RGB(c[0], c[1], c[2]));
        put_s(put_s(put_n(t, i + 1, 0), " "), SW_MOOD[i]);
        cv_text(x + 11, y + 1, &FONT_XS, t, i == m ? C_BLACK : C_HI);
    }
    if (want_hold)
        put_s(t, "HELD: PLAY LETS IT GO ON");
    else if (want[M_WHICH])
        put_s(t, "IT STAYS HERE. MOOD AT ALL: IT GOES ON");
    else if (next < 0)
        put_s(t, "NO MOODS: TURN HOW FAR UP");
    else {
        b = put_s(put_s(t, "NEXT: "), SW_MOOD[next]);
        put_n(put_s(b, " FROM BAR "), bar, 0);
    }
    cv_text(X0, hh - 18, &FONT_XS, t, C_WHITE);
    cv_blit(0, (uint32_t)top);
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------------------ values --- */
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 134
#define Y_DIAL 180

static void draw_top(void)
{
    if (on_moods())
        draw_moods(Y_PIC, Y_LINE - Y_PIC);
    else if (ui.voice == V_TIDES)
        draw_tides(Y_PIC, Y_LINE - Y_PIC);
    else
        draw_picture(Y_PIC, Y_LINE - Y_PIC);
}

/* under the name: the button that opened this, which of its pages it is, and what the same button opens next */
static void draw_where(void)
{
    static const char *const BTN[NSECT] = { "HOME", "ENV", "LFO", "FX" };
    const char *btn, *name, *next = 0;
    char t[40];
    int32_t x;
    int n = 1, at = page_at(ui.voice, ui.sect, ui.page, &n), pg = ui.page;
    btn = ui.voice == V_TIDES ? "SEQ" : ui.voice == V_ALL ? "GLO" : BTN[ui.sect];
    name = at < 0 ? "" : PAGE[at].name;
    if (n > 1)
        next = PAGE[page_at(ui.voice, ui.sect, (pg + 1) % n, 0)].name;
    if (ui.scr == SCR_SAVE) {
        btn = "SAVE";
        name = "THEN A BLACK KEY";
        next = "BACK";
        n = 1;
    } else if (ui.voice == V_ALL) {      /* its own page, then the list's */
        n = 1 + (lists() ? lists() : 1);
        pg = ui.scr == SCR_CHANGED ? 1 + ui.list : 0;
        name = pg ? "CHANGED" : name;
        next = pg + 1 < n ? pg ? "MORE" : "CHANGED" : "TEMPO";
    }
    cv_begin(240, Y_PIC - Y_WHERE, C_BLACK);
    x = text_w(&FONT_XS, btn) + 8;
    cv_rect(X0, 0, x, 15, C_WHITE);
    cv_text(X0 + 4, 0, &FONT_XS, btn, C_BLACK);
    put_s(t, name);
    if (n > 1)
        put_n(put_s(put_n(put_s(put_s(t, name), "  "), pg + 1, 0), "/"), n, 0);
    cv_text(X0 + x + 6, 0, &FONT_XS, t, C_WHITE);
    if (next) {
        put_s(put_s(t, "AGAIN: "), next);
        cv_text(232 - text_w(&FONT_XS, t), 0, &FONT_XS, t, C_GRAY);
    }
    cv_blit(0, Y_WHERE);
}

static void draw_head(void)
{
    char t[40], *b;
    cv_begin(240, Y_WHERE, C_BLACK);
    if (ui.scr == SCR_SAVE)
        b = put_s(t, "KEEP THIS SOUND");
    else if (ui.scr == SCR_CHANGED) {
        b = put_s(t, "CHANGED");
    } else {
        b = put_s(t, on_moods() ? "MOODS" : VOICE[ui.voice]);
    }
    cv_text(X0, 1, &FONT_B, t, C_WHITE);
    if (ui.note[0])
        put_s(t, ui.note);
    else if (ui.temp_on)
        put_s(t, "ONLY WHILE YOU HOLD IT");
    else {
        b = put_s(t, want[M_WHICH] == 1 ? "" : SW_MOOD[mood_now()]);
        b = put_n(put_s(b, want[M_WHICH] == 1 ? "BAR " : "  BAR "), core.place + 1, 0);
        if (core.crumble > 0.05f)
            put_s(put_n(put_s(b, "  APART "), (int32_t)(100.0f * core.crumble), 0), "%");
    }
    cv_text(232 - text_w(&FONT_XS, t), 2, &FONT_XS, t, ui.temp_on ? RED : ui.note[0] ? C_WHITE : C_GRAY);
    cv_blit(0, 0);
    draw_where();
}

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
        cut = cut ? cut : n;
        t[cut] = 0;
        cv_text(x, y, f, t, c);
        y += h;
        s += cut;
        while (*s == ' ')
            s++;
    }
    return y;
}

/* how far the line bends p of voice v, a part of what it can: 0 when it has no hold of it */
static float hung_by(int v, int p)
{
    float by;
    if (v == SW_HUM || v >= SW_VOICES || sw_target(v, want[SW_PART[v].at]) != p)
        return 0.0f;
    by = 0.01f * (float)want[SW_PART[v].by];
    return v == SW_BUZZ && p == Z_RING ? by + core.m_grip : by;
}

static float base_of(int p)              /* as the mood has it, and the round */
{
    return p == Z_RING ? p_clamp(core.eff[p] * core.m_ring, (float)SK_PAR[p].lo, (float)SK_PAR[p].hi) : core.eff[p];
}

/* why turning p is not heard, or NULL */
static const char *quiet(int p)
{
    int v = sw_voice_of(p);
    if (SK_PAR[p].need && want[SK_PAR[p].need - 1] == SK_PAR[p].need_not) {
        if (p >= L_WAVES && p <= L_SHAPE) {
            int i;
            for (i = SW_KICK; i < SW_VOICES; i++)
                if (want[SW_PART[i].by])
                    return 0;
            return core.m_grip != 0.0f ? 0 : "NOTHING HANGS ON THE LINE. SEE A SOUND'S LFO";
        }
        if (part_at(p) >= 0)
            return "TURN HOW FAR UP";
        if (p == M_FAR || p == M_EVERY || p == M_CROSS)
            return "IT STAYS IN THE WALL: TURN MOOD";
        if (p == K_DROP || p == K_REST)
            return p == K_DROP ? "TOP AND REST ARE TOO CLOSE TO HEAR IT" : "THE DROP IS TOO SLOW TO GET THERE";
        if (p == K_GONE || p == K_EVERY || p == R_CTIDE)
            return p == R_CTIDE ? "NOTHING COMES APART: TURN CRUMBLE UP" : p == K_EVERY ? "IT IS NEVER GONE: SEE GONE" : 0;
        if (v >= 0 && p == SW_PART[v].ebb)
            return "IT ALWAYS STAYS IN: TURN TIDE UP";
        return p == W_TURN ? "IT HITS ALL SIXTEEN: NOTHING TO TURN" : "SILENT NOW: TURN CLICK UP";
    }
    if (v < 0 || v >= SW_VOICES)
        return 0;
    if (!(want_heard >> v & 1u))
        return "ANOTHER SOUND IS ALONE: EDIT";
    if (want_out >> v & 1u)
        return "YOU TOOK IT OUT: ARP BRINGS IT BACK";
    if (want[SW_PART[v].level] == 0)
        return "ITS LEVEL IS AT 0";
    return 0;
}

/* where its tide is, in words: "IN. LOWER FROM BAR 19", "OUT. BACK AT BAR 48" */
static void when(char *t, int v)
{
    int at = core.place, n;
    float a = sw_tide(&core, v, (float)at), b;
    if (want_out >> v & 1u) {
        put_s(t, "YOU TOOK IT OUT: ARP");
        return;
    }
    if (core.touch[v] > 0 && a < 0.9f) {
        put_s(t, "IN WHILE YOUR HAND IS ON IT");
        return;
    }
    for (n = 1; n < 260; n++) {
        b = sw_tide(&core, v, (float)(at + n));
        if (a <= 0.0f ? b > 0.0f : a >= 1.0f ? b < 1.0f : b <= 0.0f || b >= 1.0f || (b - a) * (sw_tide(&core, v, (float)(at + n + 1)) - b) < 0.0f)
            break;
    }
    if (n == 260) {
        put_s(t, a > 0.0f ? "ALWAYS IN" : "OUT");
        return;
    }
    b = sw_tide(&core, v, (float)(at + n));
    put_n(put_s(t, a <= 0.0f ? "OUT. BACK AT BAR " : a >= 1.0f ? "ALL IN. LOWER FROM BAR " : b > a ? "COMING IN. THERE AT BAR " : b <= 0.0f ? "GOING. OUT AT BAR " : "GOING. LOWEST AT BAR "), at + n + 1, 0);
}

static void draw_line(void)
{
    char t[72], *b;
    const char *s;
    int v = ui.voice, p;
    float by;
    cv_begin(240, Y_DIAL - Y_LINE, C_BLACK);
    if (ui.scr == SCR_SAVE)
        cv_text(X0, 8, &FONT_B, "PRESS A BLACK KEY", C_WHITE);
    else if (ui.turned >= 0) {
        b = put_s(put_name(t, ui.turned), "  ");
        put_value(b, ui.turned, want[ui.turned]);
        cv_text(X0, 1, &FONT_B, t, C_WHITE);
        s = quiet(ui.turned);
        wrap(X0, 17, 226, &FONT_XS, 14, s ? s : SK_PAR[ui.turned].say, s ? RED : C_HI);
    } else if (v < SW_VOICES && v != SW_HUM && ui.sect == S_LFO) {   /* what hangs on the line, and between where and where */
        p = sw_target(v, want[SW_PART[v].at]);
        by = hung_by(v, p) * 0.01f * (float)want[L_HEIGHT];
        if (by == 0.0f)
            wrap(X0, 2, 226, &FONT_XS, 14, "NOTHING HANGS ON THE LINE YET. TURN HOW FAR", C_HI);
        else {
            float lo = sw_moved(p, base_of(p), by < 0.0f ? by : -by), hi = sw_moved(p, base_of(p), by < 0.0f ? -by : by);
            b = put_s(put_label(t, p), " ");
            b = put_n(b, (int32_t)(lo + 0.5f), SK_PAR[p].dec);
            b = put_n(put_s(b, " TO "), (int32_t)(hi + 0.5f), SK_PAR[p].dec);
            put_s(put_s(b, " "), SK_PAR[p].unit);
            cv_text(X0, 1, &FONT_B, t, RED);
            cv_text(X0, 18, &FONT_XS, "BY WHERE THE LINE CROSSES EACH COLUMN", C_HI);
        }
    } else {
        s = on_moods() ? "WHITE KEYS 1 TO 8: GO THERE NOW" : v == V_TIDES ? "HOW FAR IN EACH IS. WHITE KEYS: GO THERE" : v == V_ALL ? "WHAT EVERY SOUND SHARES"
          : v == SW_HUM ? ui.sect == S_LFO ? "THE LINE ABOVE. IT BENDS WHAT HANGS ON IT" : "WHITE KEYS: THE KEY IT HUMS IN"
          : want[SW_PART[v].own] ? "YOUR COLUMNS. HITS GIVES THEM BACK" : "WHITE KEYS: ITS COLUMNS";
        cv_text(X0, 2, &FONT_XS, s, C_HI);
        t[0] = 0;
        if (on_moods())
            put_s(t, want[M_WHICH] ? "BLACK KEY 6 GOES THROUGH ALL EIGHT" : "FROM ANY PAGE: TURN PRESET");
        else if (v == V_TIDES) {
            static const uint8_t WHO[4] = { SW_HUM, SW_BUZZ, SW_WALL, SW_PIP };
            static const uint16_t C[4] = { RED, RGB(255, 255, 255), RGB(105, 105, 115), RGB(255, 150, 160) };
            for (p = 0; p < 4; p++) {
                cv_rect(X0 + 58 * p, 23, 6, 6, C[p]);
                cv_text(X0 + 58 * p + 10, 19, &FONT_XS, VOICE[WHO[p]], C_GRAY);
            }
        } else if (v < SW_VOICES)
            when(t, v);
        cv_text(X0, 19, &FONT_XS, v == V_ALL ? "HOLD REC: BREAK IT, FOR AS LONG AS YOU HOLD" : t, C_GRAY);
    }
    cv_blit(0, Y_LINE);
}

/* a value's place on its dial, 0..135 */
static int place(int p, float v)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi, k = 0.0f;
    if (SK_PAR[p].unit[0] == 'H' || p == Z_RING)
        k = 0.06f * hi - lo;             /* what is wide goes by its ratios, near enough: as much turn low down as high up */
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

/* the value as the voice's last hit had it */
static int live_at(int v, int p, float by)
{
    return place(p, sw_moved(p, base_of(p), by * sw_line(&core, ((float)core.at[v] + 0.5f) * (1.0f / 16.0f))));
}

static void draw_dial(int32_t cx, int32_t cy, int p, int hot)
{
    float by = hung_by(ui.voice, p), h = by * 0.01f * (float)want[L_HEIGHT];
    int i, r, at = place(p, (float)want[p]);
    for (i = 0; i <= 135; i++) {
        for (r = 20; r <= 26; r++)
            dial_dot(cx, cy, i, r, 1, i <= at ? (hot ? C_WHITE : C_HI) : C_LINE);
        if (i == at)
            for (r = 6; r <= 21; r++)
                dial_dot(cx, cy, i, r, 2, C_WHITE);
    }
    if (by != 0.0f) {                    /* red: how far the line bends it, and what its last hit had */
        int a = place(p, sw_moved(p, base_of(p), h)), b = place(p, sw_moved(p, base_of(p), -h));
        for (i = a < b ? a : b; i <= (a < b ? b : a); i++)
            dial_dot(cx, cy, i, 31, 1, RED);
        dial_dot(cx, cy, live_at(ui.voice, p, by), 25, 5, RED);
    } else if (place(p, base_of(p)) != at)
        dial_dot(cx, cy, place(p, base_of(p)), 25, 5, RED);   /* the mood's, and this round's */
}

static void draw_dials(void)
{
    int k, at = page_at(ui.voice, ui.sect, ui.page, 0);
    char t[40];
    cv_begin(240, 240 - Y_DIAL, C_BLACK);
    if (at < 0)
        cv_text(X0, 16, &FONT_XS, "NOTHING OF THIS SOUND IS HERE", C_GRAY);
    for (k = 0; k < 4 && at >= 0; k++) {
        const char *l = PAGE[at].k[k].label;
        int p = PAGE[at].k[k].p, hot = ui.turned == p && l;
        int32_t cx = 30 + 60 * k;
        if (!l)
            continue;
        cv_text(cx - text_w(&FONT_T, l) / 2, 0, &FONT_T, l, hot ? C_WHITE : C_GRAY);
        draw_dial(cx, 28, p, hot);
        put_value(t, p, want[p]);
        cv_text(cx - text_w(&FONT_XS, t) / 2, 44, &FONT_XS, t, want[p] == SK_PAR[p].def ? C_AMB : C_WHITE);   /* white: moved */
    }
    cv_blit(0, Y_DIAL);
}

static void draw_moving(void)            /* the dials again, when a red dot has moved */
{
    int k, sum = 0, at = page_at(ui.voice, ui.sect, ui.page, 0);
    for (k = 0; k < 4 && at >= 0; k++) {
        int p = PAGE[at].k[k].p;
        float by = hung_by(ui.voice, p);
        if (PAGE[at].k[k].label)
            sum = sum * 137 + (by != 0.0f ? live_at(ui.voice, p, by) : place(p, base_of(p))) + 1;
    }
    if (sum != ui.live) {
        ui.live = sum;
        draw_dials();
    }
}

static void draw_changed(void)
{
    int p, n = 0;
    char t[40];
    cv_begin(240, Y_DIAL - Y_PIC, C_BLACK);
    for (p = 0; p < NP; p++) {
        if (want[p] == SK_PAR[p].def)
            continue;
        if (n / LIST == ui.list) {
            int32_t y = 4 + 16 * (n % LIST);
            put_name(t, p);
            cv_text(X0, y, &FONT_XS, t, C_GRAY);
            put_value(t, p, want[p]);
            cv_text(232 - text_w(&FONT_XS, t), y, &FONT_XS, t, C_WHITE);
        }
        n++;
    }
    if (!n)
        wrap(X0, 20, 224, &FONT_B, 20, "NOTHING. IT IS ALL AS THE PAGE HAD IT.", C_HI);
    cv_blit(0, Y_PIC);
}

static void draw_save(void)
{
    int k;
    char t[8];
    cv_begin(240, Y_LINE - Y_PIC, C_BLACK);
    for (k = 0; k < NSOUND; k++) {
        int32_t x = X0 + 38 * (k % 6), y = 14 + 40 * (k / 6);
        int full = (int)(set.used >> k & 1u);
        cv_rect(x, y, 32, 32, full ? C_AMB : C_LINE);
        put_n(t, k + 1, 0);
        cv_text(x + (32 - text_w(&FONT_XS, t)) / 2, y + 9, &FONT_XS, t, full ? C_BLACK : C_GRAY);
    }
    cv_blit(0, Y_PIC);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.turned = ui.spun = -1;
    ui.voice = ui.home = SW_BUZZ;
    ui.at = set.at;
    ui.nz = 7u;
    ui.bare = 1;                         /* the first thing is the picture */
    ui.redraw = 1;
}

void app_frame(void)
{
    static int32_t head;
    uint32_t now = plat_ms();
    int32_t h;
    input();
    ann_tick(now);
    if (ui.turned >= 0 && now - ui.turned_at > 1800u) {
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && now - ui.note_at > 1800u) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    if (!ui.bare && ui.scr == SCR_PAGE && now - ui.touched_at > 7000u) {   /* the hand is gone: the picture again */
        ui.bare = 1;
        ui.redraw = 1;
    }
    if (ui.bare) {
        if (ui.redraw || now - ui.drawn_at >= 33u)
            draw_picture(0, 240);
        ui.redraw = 0;
        return;
    }
    h = core.place;
    if (ui.redraw) {
        ui.redraw = 0;
        draw_head();
        if (ui.scr == SCR_CHANGED)
            draw_changed();
        else {
            if (ui.scr == SCR_SAVE)
                draw_save();
            else
                draw_top();
            draw_line();
        }
        draw_dials();
    } else if (ui.scr == SCR_PAGE && now - ui.drawn_at >= 33u) {
        draw_top();
        draw_moving();
        if (h != head) {
            draw_head();
            draw_line();
        }
    }
    head = h;
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name as the audio side has it; bar, round (from 1), step; out (what ARP took, as bits); in (how far in the sound in hand is, %); heard (the voices let through, as
 * bits); mood (from 1); on (the voice whose page is up, times ten, and which of its pages); fifth (the hum's, as the mood has it); lit (how many columns glow now); bare; at (the sound, from 1); edited; changed; columns (of the sound in hand, as bits); reach (how many
 * values have a dial or are the keys'); sound, clips, bad as every sketch */
int app_expect(const char *what, int *got)
{
    int p, i, k, n = 0;
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p];
            return 1;
        }
    if (!strcmp(what, "bar"))
        *got = core.place + 1;
    else if (!strcmp(what, "round"))
        *got = core.round + 1;
    else if (!strcmp(what, "mood"))
        *got = sw_mood(&core) + 1;
    else if (!strcmp(what, "fifth"))
        *got = (int)(core.eff[H_FIFTH] + 0.5f);
    else if (!strcmp(what, "on"))
        *got = ui.voice * 10 + ui.page;
    else if (!strcmp(what, "step"))
        *got = shown_step;
    else if (!strcmp(what, "heard"))
        *got = (int)applied_heard;
    else if (!strcmp(what, "out"))
        *got = (int)applied_out;
    else if (!strcmp(what, "in"))
        *got = (int)(100.0f * core.tide[ui.home]);
    else if (!strcmp(what, "columns"))
        *got = ui.home == SW_HUM ? 0 : (int)sw_mask(&core, ui.home);
    else if (!strcmp(what, "bare"))
        *got = ui.bare;
    else if (!strcmp(what, "at"))
        *got = ui.at + 1;
    else if (!strcmp(what, "edited"))
        *got = ui.edited;
    else if (!strcmp(what, "changed"))
        *got = changed();
    else if (!strcmp(what, "sound"))
        *got = (int)out_sound;
    else if (!strcmp(what, "clips"))
        *got = (int)out_clips;
    else if (!strcmp(what, "bad"))
        *got = (int)out_bad;
    else if (!strcmp(what, "lit")) {
        for (i = 0; i < SW_COLS; i++)
            n += core.glow[SW_BUZZ][i] > 0.3f;
        *got = n;
    } else if (!strcmp(what, "reach")) {
        for (p = 0; p < NP; p++) {
            int has = 0;
            for (i = SW_KICK; i < SW_VOICES; i++)
                has |= SW_PART[i].own == p;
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
