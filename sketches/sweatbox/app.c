/* SPDX-License-Identifier: MPL-2.0 */
/* SWEATBOX's app. The screen is the room: a sauna and the bears in it, or black plastic; a lamp that comes on with the kick, and the
 * sixteen things on the wall over the sixteen white keys, each shaking as far as it really rings. While the beat is out it always says what brings it back.
 *   PLAY          cuts everything. Again: the kick is back with the next beat
 *   WHITE KEYS    bang on it. In the dark each bang counts, and the crowd repeats it a bar later
 *   HOME          the metal; ENV the kick; ARP bass and drone; SEL drip, tick, knock; LFO what comes and goes; SEQ the way back and the
 *                 crowd; FX the room; GLO tempo, key. The same button again: its next page, as the page says. SELECT, OCT: through all
 *   HOME, held    the controls go, the room has the screen; held again, or any page: they are back
 *   REC           the crowd stays over the beat, and repeats what you bang there too
 *   PRESET, BLACK KEYS   the sounds: four of its own, seven to keep. The same key again: what was there before. SAVE, then a black key
 *   ALGO          a bar on or back, for what comes and goes
 *   EDIT          who is in the room: the bears in the sauna (parts/k_bears.h), or nobody, and black plastic on the walls
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start.
 * The words, the dials and the speed of a spun knob are sketches/sinewall/app.c's; HOME held is sketches/woe/app.c's. */
#define NP SK_DEEP
#define NSOUND 11
#define SET_MAGIC 0x31425753u            /* "SWB1" */

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

static volatile int16_t want[NP];        /* the main loop's values */
static volatile int16_t applied[NP];     /* what the audio side last sent the core */
static volatile int32_t want_place = -1, want_keep;
#define NQ 16u                           /* what hands did, on its way to the core: a white key; Q_PLAY; Q_TOUCH + a voice */
enum { Q_PLAY = 32, Q_TOUCH = 64 };
static volatile uint8_t q_do[NQ];
static volatile uint32_t q_in, q_out;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

static struct {
    uint32_t magic;
    uint16_t used;                       /* bit k: black key k holds a sound. BAGS: it starts on the black plastic */
    int16_t at;                          /* the sound it starts on */
    int16_t slot[NSOUND][NP];
} set;

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_ENV, S_ARP, S_SEL, S_LFO, S_SEQ, S_FX, S_GLO, NSECT };
static const char *const SECT[NSECT] = { "HOME", "ENV", "ARP", "SEL", "LFO", "SEQ", "FX", "GLO" };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_ARP, B_SEL, B_LFO, B_SEQ, B_FX, B_GLO };
typedef struct { uint8_t sect; const char *name, *say; struct { uint8_t p; const char *label; } k[4]; } page_t;
#define NONE { 0, 0 }
static const page_t PAGE[] = {
    { S_HOME, "METAL", "WHITE KEYS: BANG ON THE WALL", { { M_HIT, "HIT WITH" }, { M_RING, "RING" }, { M_TUNE, "TUNE" }, { M_LEVEL, "LEVEL" } } },
    { S_HOME, "LOOSE", "SCREWS, AND WHAT THE BEAT SHAKES", { { M_RATTLE, "RATTLE" }, { M_SHUDDER, "SHUDDER" }, { M_SPREAD, "SPREAD" }, { R_METAL, "TO ROOM" } } },
    { S_ENV, "KICK", "IT NEVER LEAVES UNLESS YOU CUT IT", { { K_TOP, "TOP" }, { K_REST, "REST" }, { K_LENGTH, "LENGTH" }, { K_LEVEL, "LEVEL" } } },
    { S_ENV, "KNOCK ON IT", "THE FRONT OF THE KICK", { { K_DROP, "DROP" }, { K_CLICK, "CLICK" }, { K_TONE, "ITS TONE" }, { K_DRIVE, "DRIVE" } } },
    { S_ARP, "BASS", "ONE LINE. IT KEEPS TO IT", { { B_LINE, "LINE" }, { B_LENGTH, "LENGTH" }, { B_TONE, "TONE" }, { B_LEVEL, "LEVEL" } } },
    { S_ARP, "DRONE", "BEHIND IT ALL. LFO: HOW IT COMES AND GOES", { { G_TONE, "TONE" }, { G_BEAT, "THROB" }, { G_CHORD, "FIFTH" }, { G_LEVEL, "LEVEL" } } },
    { S_ARP, "BASS DIRT", "HOW THE BASS MOVES", { { B_DRIVE, "DRIVE" }, { B_BREATHE, "BREATHE" }, NONE, NONE } },
    { S_SEL, "DRIP", "A LOOP THAT SLIDES OVER THE KICK", { { D_TONE, "TONE" }, { D_RES, "RESO" }, { D_LOOP, "LOOP" }, { D_LEVEL, "LEVEL" } } },
    { S_SEL, "DRIP ECHO", "THE SAME DRIP, FURTHER DOWN THE HALL", { { D_TUNE, "TUNE" }, { D_LENGTH, "LENGTH" }, { D_ECHO, "ECHO" }, { D_AGAIN, "AGAIN" } } },
    { S_SEL, "TICK", "DUST ON TOP", { { T_TONE, "TONE" }, { T_LENGTH, "LENGTH" }, { T_GHOST, "GHOSTS" }, { T_LEVEL, "LEVEL" } } },
    { S_SEL, "FAR PIPE", "SOMEBODY AT THE BACK KNOCKS", { { N_LOOP, "LOOP" }, { N_WHERE, "WHICH KEY" }, NONE, { N_LEVEL, "LEVEL" } } },
    { S_LFO, "TIDES", "BARS TO COME IN, GO, AND COME AGAIN", { { W_TICK, "TICK" }, { W_DRIP, "DRIP" }, { W_KNOCK, "FAR PIPE" }, { W_DRONE, "DRONE" } } },
    { S_SEQ, "WAY BACK", "WHAT BRINGS THE BEAT BACK, AND HOW", { { C_BANGS, "BANGS" }, { C_WAIT, "OR WAIT" }, { C_REST, "THE REST" }, { C_STAYS, "CROWD STAYS" } } },
    { S_SEQ, "CROWD", "THEY REPEAT YOUR BANGS, A BAR LATER", { { O_PEOPLE, "PEOPLE" }, { O_LOOSE, "LOOSE" }, { O_STOMP, "STOMP" }, { O_LEVEL, "LEVEL" } } },
    { S_FX, "ROOM", "THE WAREHOUSE ITSELF", { { R_LEVEL, "ROOM" }, { R_TIME, "TIME" }, { R_TONE, "TONE" }, { P_DIRT, "DIRT" } } },
    { S_FX, "BARE ROOM", "WHAT IS LEFT WHEN ALL IS CUT", { { R_HUM, "MAINS" }, { R_AIR, "AC" }, { P_PUSH, "KICK PUSH" }, NONE } },
    { S_GLO, "ALL OF IT", "WHAT EVERY SOUND SHARES", { { P_TEMPO, "TEMPO" }, { P_KEY, "KEY" }, { P_SWING, "SWING" }, NONE } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define X0 8
#define HOT RGB(255, 74, 40)

#define BAGS 0x8000u

static struct {
    int32_t page, save, bare;            /* bare: 1 the hand is gone, 2 HOME was held: the room has the screen */
    uint32_t drawn_at, touched_at, turned_at, note_at, told_at, btn, keys, spun_at, home_at;
    int32_t home_waits, turned, spun, mid;
    float speed, owed;
    int32_t at, was_at;
    int16_t was[NP];
    uint32_t bang_n, struck_at;
    int32_t seen;                        /* what the screen's words were made from */
    uint8_t bags, edited, was_edited, was_ok, redraw, full, dark;   /* dark: a knob was let go of in the cut, or PLAY just made it */
    char note[34];
    uint32_t nz;
} ui;

static int hold_in(int p, int v) { return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v; }

void app_init(void)
{
    int k, p, ok = plat_store_size(OBJ_SETTINGS) == (int)sizeof set && plat_store_load(OBJ_SETTINGS, &set, sizeof set) == (int)sizeof set &&
                   set.magic == SET_MAGIC;
    if (!ok) {
        set.magic = SET_MAGIC;
        set.used = 0;
        set.at = 0;
    }
    for (k = 0; k < NSOUND; k++) {
        for (p = 0; p < NP; p++) {
            if (!(set.used >> k & 1u))
                set.slot[k][p] = (int16_t)sb_sound(k, p);
            set.slot[k][p] = (int16_t)hold_in(p, set.slot[k][p]);
        }
        if (k < SB_SOUNDS)
            set.used |= (uint16_t)(1u << k);
    }
    if (set.at < 0 || set.at >= NSOUND || !(set.used >> set.at & 1u))
        set.at = 0;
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
    int32_t w;
    int p;
    for (p = 0; p < NP; p++) {
        int16_t x = want[p];
        if (x != applied[p]) {
            applied[p] = x;
            sk_deep(&core, p, x);
        }
    }
    sb_keep(&core, want_keep);
    if ((w = want_place) >= 0) {
        sb_jump(&core, w);
        want_place = -1;
    }
    while (q_out != q_in) {
        uint8_t h = q_do[q_out % NQ];
        q_out++;
        if (h >= Q_TOUCH)
            sb_touch(&core, h - Q_TOUCH);
        else if (h != Q_PLAY)
            sb_bang(&core, h);
        else if (core.st == SB_ON)
            sb_cut(&core);
        else
            sb_back(&core);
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


static char *put_value(char *b, int p, int v)
{
    if (p == N_WHERE)
        return put_s(b, SB_THING[(v - 1) & 15]);
    if (v == 0 && p >= W_TICK && p <= W_DRONE)
        return put_s(b, "STAYS");
    b = put_n(b, v, SK_PAR[p].dec);
    return SK_PAR[p].unit[0] ? put_s(put_s(b, " "), SK_PAR[p].unit) : b;
}

/* "3 BARS", "1 BAR", "3 BEATS": n 16ths, rounded up */
static char *put_time(char *b, int n)
{
    int beats = (n + 3) / 4, many = beats > 4 ? (beats + 3) / 4 : beats;
    return put_s(put_n(b, many, 0), beats > 4 ? many == 1 ? " BAR" : " BARS" : many == 1 ? " BEAT" : " BEATS");
}

/* ------------------------------------------------------------------- hands --- */
static int cut(void) { return core.st != SB_ON; }

static int pages(int s, int *first)      /* how many a button has */
{
    int i, n = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == s && !n++)
            *first = i;
    return n;
}

/* ms since a time kept as plat_ms() | 1u (0 is "none"). Signed: the | 1u can put it 1 ms ahead of the clock, and unsigned
 * that reads as 49 days, so a tap on HOME counted as a hold on every even millisecond */
static int32_t since(uint32_t t)
{
    return (int32_t)(plat_ms() - t);
}

static void go(int page)
{
    ui.page = (page + NPAGE) % NPAGE;
    ui.turned = -1;
    ui.save = ui.bare = ui.dark = 0;
    ui.note[0] = 0;
    ui.told_at = plat_ms() | 1u;
    ui.redraw = 1;
    app_say(SECT[PAGE[ui.page].sect], PAGE[ui.page].name);
}

static void section(int s)               /* its first page; again: its next */
{
    int first = 0, n = pages(s, &first);
    if (ui.full && PAGE[ui.page].sect == s)
        go(ui.page);                     /* it was not on the screen: now it is */
    else
        go(PAGE[ui.page].sect == s && !ui.save ? first + (ui.page - first + 1) % n : first);
}

static void send(uint32_t h)
{
    if (q_in - q_out < NQ) {
        *(volatile uint8_t *)&q_do[q_in % NQ] = (uint8_t)h;
        q_in++;
    }
}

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
        note(ui.bare ? "HOLD HOME: THE CONTROLS" : "HOLD HOME: ONLY THE ROOM", "");
    } else if (!down) {
        ui.home_at = 0;
        if (ui.home_waits == 2)
            go(ui.page);
        else if (ui.home_waits)
            section(S_HOME);
    }
}

static void recall(int k)
{
    int p, at = ui.at, ed = ui.edited, back = k == ui.at && !ui.edited && ui.was_ok;
    if (!(set.used >> k & 1u)) {
        note_n("NOTHING YET ON BLACK KEY ", k + 1);
        return;
    }
    for (p = 0; p < NP; p++) {
        int16_t v = want[p];
        want[p] = back ? ui.was[p] : set.slot[k][p];
        ui.was[p] = v;
    }
    ui.at = back ? ui.was_at : k;
    ui.edited = back ? ui.was_edited : 0;
    ui.was_at = at;
    ui.was_edited = (uint8_t)ed;
    ui.was_ok = 1;
    if (back)
        note("BACK TO WHAT IT WAS", "");
    else if (k < SB_SOUNDS)
        note(SB_SOUND[k], "");
    else
        note_n("SOUND ", k + 1);
}

static void keep_on(int k)
{
    int p;
    for (p = 0; p < NP; p++)
        set.slot[k][p] = want[p];
    set.used = (uint16_t)((set.used & ~BAGS) | 1u << k | (ui.bags ? BAGS : 0u));
    set.at = (int16_t)k;
    ui.at = k;
    ui.edited = 0;
    ui.save = 0;
    note_n(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "KEPT ON BLACK KEY " : "NOT SAVED: BLACK KEY ", k + 1);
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
        send(Q_PLAY);
        ui.note[0] = 0;
        ui.turned = -1;
        ui.save = 0;
        ui.dark = 1;
        app_say(cut() ? "THE KICK, ON THE NEXT BEAT" : "ALL CUT. BANG THE WHITE KEYS TO BRING IT BACK", "");
        break;
    case B_REC:
        want_keep = !want_keep;
        note(want_keep ? "THE CROWD STAYS, AND LEARNS" : "THE CROWD CAN GO", "");
        break;
    case B_SAVE:
        ui.save = !ui.save;
        ui.bare = 0;
        break;
    case B_OCTDN: go(ui.page - 1); break;
    case B_OCTUP: go(ui.page + 1); break;
    case B_EDIT:
        ui.bags = !ui.bags;
        note(ui.bags ? "EDIT: BLACK PLASTIC" : "EDIT: THE BEARS", "");
        break;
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
        v = sb_step(p, v, 1);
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
    int p, v;
    char t[48], u[32];
    if (!PAGE[ui.page].k[k].label) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    p = PAGE[ui.page].k[k].p;
    if (p == ui.spun && plat_ms() - ui.spun_at > 150u)
        ui.mid = 0;
    v = sb_step(p, want[p], quick(p, e));
    if (ui.mid && p == ui.spun && !want[p])
        return;                          /* still the spin that stopped in the middle */
    ui.mid = 0;
    if (SK_PAR[p].lo < 0 && ((v < 0 && want[p] > 0) || (v > 0 && want[p] < 0)))
        v = 0, ui.mid = 1;               /* a spin stops in the middle, until the hand rests */
    ui.save = 0;
    ui.dark = 0;
    ui.turned = p;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    if (ui.bare == 1)
        ui.bare = 0;
    if (v == want[p])
        return;
    want[p] = (int16_t)v;
    ui.edited = 1;
    if (sb_voice_of(p) >= 0 && !(p >= W_TICK && p <= W_DRONE))
        send(Q_TOUCH + (uint32_t)sb_voice_of(p));   /* what is turned is heard, wherever its tide is */
    put_name(t, p);
    put_value(u, p, v);
    app_say(t, u);
}

static void lights(void)
{
    static const uint8_t WHITE[SB_KEYS] = PLAT_WHITE_KEYS, BLACK[NSOUND] = PLAT_BLACK_KEYS;
    uint32_t lit = 0, keys = 0, dim = 0;
    int k;
    if (cut() ? shown_step % 2 == 0 : shown_step >= 0 && shown_step % 4 == 0)
        lit |= 1u << B_PLAY;             /* in the dark it blinks twice as fast: this is the way out */
    if (want_keep)
        lit |= 1u << B_REC;
    lit |= 1u << (ui.save ? B_SAVE : SECT_BTN[PAGE[ui.page].sect]);
    for (k = 0; k < SB_KEYS; k++) {      /* what rings is lit; in the dark the rest ask for it */
        if (core.glow[k] > 0.05f)
            keys |= 1u << WHITE[k];
        if (cut())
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
    static const uint8_t WHITE[SB_KEYS] = PLAT_WHITE_KEYS, BLACK[NSOUND] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys;
    int32_t e;
    int k, any = 0;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < SB_KEYS; k++)
        if (down >> WHITE[k] & 1u) {
            send((uint32_t)k);
            ui.struck_at = plat_ms() | 1u;
            app_say(SB_THING[k], "");
        }
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u) {
            button(k);
            any |= k != B_PLAY;
        }
    home_held((int)(btn >> B_HOME & 1u));
    if ((e = plat_enc(EN_SELECT)) != 0) {
        go(ui.page + (e > 0 ? 1 : -1));
        any = 1;
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        int32_t to = (want_place >= 0 ? want_place : core.place) + e;
        want_place = to < 0 ? 0 : to;
        note_n("BAR ", want_place + 1);
        any = 1;
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        k = ui.at;
        do
            k = (k + (e > 0 ? 1 : NSOUND - 1)) % NSOUND;
        while (!(set.used >> k & 1u));
        recall(k);
        any = 1;
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0) {
            turn(k, e);
            any = 1;
        }
    for (k = 0; k < NSOUND; k++)
        if (down >> BLACK[k] & 1u) {
            if (ui.save)
                keep_on(k);
            else
                recall(k);
            any = 1;
        }
    if (any) {
        ui.touched_at = plat_ms();
        ui.dark = 0;
        if (ui.bare == 1) {
            ui.bare = 0;
            ui.redraw = 1;
        }
    }
    lights();
}

void app_input_only(void) { input(); }

/* ---------------------------------------------------------------- the room --- */
#define TW 120                           /* two pixels a cell */
static uint8_t bag[TW * TW] PLAT_POOL;   /* the plastic on the wall: how much light each crease throws back */
#define DROPS 22
static struct { int16_t x, y, v; } drop[DROPS];   /* sweat, y and v in 16ths of a pixel; v 0: none */
static uint32_t drop_n;

static uint32_t lattice(int32_t x, int32_t y, uint32_t s)
{
    uint32_t z = (uint32_t)x * 2654435761u ^ (uint32_t)y * 0x9E3779B1u ^ s * 0x85EBCA77u;
    z ^= z >> 15; z *= 0x2C1B3C6Du; z ^= z >> 13;
    return z & 255u;
}

static int32_t crumple(int32_t x, int32_t y, int32_t w, uint32_t s)   /* flat facets between folds, 0..255 */
{
    int32_t i = x / w, j = y / w, u = x % w, v = y % w;
    int32_t a = (int32_t)lattice(i, j, s), b = (int32_t)lattice(i + 1, j, s), c = (int32_t)lattice(i, j + 1, s), d = (int32_t)lattice(i + 1, j + 1, s);
    return u + v < w ? a + ((b - a) * u + (c - a) * v) / w : d + ((c - d) * (w - u) + (b - d) * (w - v)) / w;
}

static int32_t fold(int32_t x, int32_t y)
{
    x += crumple(y, x, 17, 5u) / 24;     /* it hangs: folds run down */
    return 5 * crumple(x * 2, y, 34, 1u) + 3 * crumple(x * 2 + y / 2, y, 15, 2u) + crumple(x * 2, y + x, 7, 3u);
}

static void hang_plastic(void)
{
    int32_t x, y;
    for (y = 0; y < TW; y++)
        for (x = 0; x < TW; x++) {
            int32_t h = fold(x, y), g = fold(x + 1, y) - h + (fold(x, y + 1) - h) / 2, b;
            g = g + 60;                  /* the lamp is to one side */
            g = g < 0 ? 0 : g > 220 ? 220 : g;
            b = g * g / 190;
            *(volatile uint8_t *)&bag[y * TW + x] = (uint8_t)(b > 255 ? 255 : b);
        }
}

static uint32_t dice(void) { return (ui.nz = ui.nz * 1664525u + 1013904223u) >> 8; }

static uint16_t ink(float r, float g, float b)
{
    return RGB((int)(255.0f * p_clamp(r, 0.0f, 1.0f)), (int)(255.0f * p_clamp(g, 0.0f, 1.0f)), (int)(255.0f * p_clamp(b, 0.0f, 1.0f)));
}

#include "k_bears.h"

/* one of the sixteen: g how far it swings now, lamp how much light is on it */
static void thing(int k, int32_t hh, float g, float lamp, uint32_t t)
{
    int32_t x = 15 * k, y, h, i;
    float sw = 7.0f * g, lit = p_clamp(0.17f + 0.5f * lamp + 1.1f * g, 0.0f, 1.0f);
    uint16_t body = ink(0.02f + 0.10f * lamp + 0.16f * g, 0.02f + 0.05f * lamp + 0.17f * g, 0.03f + 0.04f * lamp + 0.19f * g);
    uint16_t edge = ink(0.9f * lit, lit * (0.55f + 0.4f * p_clamp(2.0f * g, 0.0f, 1.0f)), lit * (0.42f + 0.6f * p_clamp(2.0f * g, 0.0f, 1.0f)));
    if (sb_kind(k) == SB_PIPE) {         /* a pipe swings between its brackets, as many waves as fit */
        uint32_t per = (uint32_t)(k & 1 ? 3 : 2) * (0x80000000u / (uint32_t)hh);
        for (y = 0; y < hh; y += 3) {
            int32_t dx = (int32_t)(8.0f + sw * p_sin((uint32_t)y * per) * p_sin(t * (900001u + 70000u * (uint32_t)k) * 97u)) - 8;
            cv_rect(x + 4 + dx, y, 7, 3, body);
            cv_rect(x + 5 + dx, y, 1, 3, edge);
        }
        for (i = 0; i <= (k & 1 ? 3 : 2); i++) {   /* the brackets stand still: where the wave does */
            y = i * (hh - 4) / (k & 1 ? 3 : 2);
            cv_rect(x + 2, y, 11, 4, body);
            cv_rect(x + 2, y, 11, 1, edge);
        }
        return;
    }
    i = (int32_t)(sw * 0.6f * (p_sin(t * 77777777u + (uint32_t)k * 0x30000000u)) + 8.5f) - 8;
    if (sb_kind(k) == SB_DUCT) {         /* a duct comes down from the roof in lengths, and bulges */
        int32_t w = 13 + (i > 0 ? i : 0);
        for (y = 0; y < hh; y += 24) {
            h = y + 22 > hh ? hh - y : 22;
            cv_rect(x + 7 - w / 2, y, w, h, body);
            cv_rect(x + 7 - w / 2, y, 1, h, edge);
            cv_rect(x + 7 - w / 2, y, w, 1, edge);
        }
        return;
    }
    h = hh / 2 + (int32_t)(lattice(k, 3, 9u) & 15u);
    y = hh / 5 + i / 2;                  /* a sheet hangs on two screws */
    cv_rect(x + 1 + i, y, 13, h, body);
    cv_rect(x + 1 + i, y, 13, 1, edge);
    cv_rect(x + 1 + i, y, 1, h, edge);
    for (y += 6; y < hh / 5 + h - 6; y += 7)
        cv_rect(x + 3 + i, y, 9, 1, edge);
}

static float light;                      /* the lamp, as it was left */

static void draw_plastic(int32_t top, int32_t hh)
{
    static uint8_t glow[TW], shift[TW];
    float g[SB_KEYS], lamp = p_clamp(core.see_kick, 0.0f, 1.2f), heat = p_clamp(core.heat, 0.0f, 1.0f), hot, foot = p_clamp(core.see_foot * 2.2f, 0.0f, 1.0f);
    uint32_t t = plat_ms();
    int32_t x, y, cells = hh / 2, wl, i, n;
    int c = cut();
    light = c ? light * 0.8f : lamp;
    hot = (c ? 1.0f : core.crowd) * heat;   /* it warms up as they bang, and cools as they go */
    wl = (int32_t)(256.0f * (0.09f + 0.85f * light + 0.16f * hot + 0.2f * foot));
    for (i = 0; i < SB_KEYS; i++) {
        g[i] = p_clamp(2.4f * core.glow[i], 0.0f, 1.0f);
        g[i] = g[i] * (2.0f - g[i]);
    }
    for (x = 0; x < TW; x++) {           /* how what rings lights the plastic round it, and shakes it */
        float a = ((float)x - 3.5f) * (1.0f / 7.5f), s = 0.0f;
        for (i = 0; i < SB_KEYS; i++) {
            float d = a - (float)i;
            s += g[i] / (1.0f + 1.6f * d * d);
        }
        s = p_clamp(s * 0.62f, 0.0f, 1.0f);
        *(volatile uint8_t *)&glow[x] = (uint8_t)(255.0f * s);
        *(volatile uint8_t *)&shift[x] = (uint8_t)(1.0f + 5.0f * s * (0.5f + 0.5f * p_sin(t * 60000001u + (uint32_t)x * 90000000u)));
    }
    cv_begin(240, (uint32_t)hh, C_BLACK);
    for (y = 0; y < cells; y++) {
        const uint8_t *row = bag + (y + (TW - cells) / 2) * TW;
        uint16_t *px = cv_px + 2 * y * 240;
        int32_t w = wl * (300 - 2 * y) >> 8;
        for (x = 0; x < TW; x++) {
            int32_t u = x + shift[x] - 1, b = row[u < TW ? u : u - TW], a = b * w >> 8, d = b * glow[x] >> 8, r, gg, bb;
            uint16_t p;
            r = a + (d * 210 >> 8);
            gg = (a * 88 >> 8) + (d * 232 >> 8);
            bb = (a * 60 >> 8) + d;
            r = r > 255 ? 255 : r;
            gg = gg > 255 ? 255 : gg;
            bb = bb > 255 ? 255 : bb;
            p = RGB(r, gg, bb);
            p = (uint16_t)(p << 8 | p >> 8);
            px[2 * x] = px[2 * x + 1] = px[2 * x + 240] = px[2 * x + 241] = p;
        }
    }
    for (i = 0; i < SB_KEYS; i++)
        thing(i, hh, g[i], p_clamp(light + 0.25f * hot + 0.3f * foot, 0.0f, 1.0f), t);
    while (ui.bang_n != core.bang_n) {   /* each bang shakes a drop loose */
        ui.bang_n++;
        i = (int32_t)(drop_n++ % DROPS);
        drop[i].x = (int16_t)(15 * core.bang_key + (int32_t)(dice() % 15u));
        drop[i].y = (int16_t)(dice() % 900u);
        drop[i].v = (int16_t)(10 + dice() % 26u);
    }
    for (i = 0; i < DROPS; i++)
        if (drop[i].v) {
            y = drop[i].y >> 4;
            cv_rect(drop[i].x, y - 7, 1, 7, ink(0.35f, 0.33f, 0.36f));
            cv_rect(drop[i].x, y, 2, 3, ink(0.85f, 0.82f, 0.86f));
            drop[i].y = (int16_t)(drop[i].y + drop[i].v);
            drop[i].v = (int16_t)(y > hh + 8 ? 0 : drop[i].v);
        }
    /* the crowd: one more head for every bang on the way, and they jump when they stomp */
    n = c || core.crowd > 0.02f ? (int32_t)(17.0f * heat * (c ? 1.0f : core.crowd) + 0.99f) : 0;
    for (i = 0; i < n; i++) {
        float rim;
        int32_t z = (int32_t)lattice(i, 7, 21u), up = (int32_t)((float)(6 + z % 7) * (c ? foot : 0.7f * light));
        x = (i * 7 % 17) * 14 + 1 + z % 5;
        y = hh - 17 - z % 8 - up;
        rim = p_clamp(0.32f + 0.6f * light + 0.5f * foot, 0.0f, 1.0f);
        cv_rect(x - 4, y + 10, 19, hh - y, ink(0.6f * rim, 0.36f * rim, 0.3f * rim));   /* what light there is comes from behind them */
        cv_rect(x - 3, y + 11, 17, hh - y, C_BLACK);
        if (i & 1) {                     /* an arm, up to the wall */
            cv_rect(x + 11, y - 8, 5, 20, ink(0.6f * rim, 0.36f * rim, 0.3f * rim));
            cv_rect(x + 12, y - 7, 3, 21, C_BLACK);
        }
        cv_rect(x + 1, y - 3, 9, 13, ink(rim, 0.6f * rim, 0.5f * rim));
        cv_rect(x - 1, y - 1, 13, 9, ink(rim, 0.6f * rim, 0.5f * rim));
        cv_rect(x + 2, y - 2, 7, 13, C_BLACK);
        cv_rect(x, y, 11, 8, C_BLACK);
    }
    cv_blit(0, (uint32_t)top);
    ui.drawn_at = plat_ms();
}

static void draw_bears(int32_t top, int32_t hh)
{
    static const uint16_t INK[NSOUND] = {    /* one color a sound */
        RGB(255, 70, 190), RGB(238, 232, 220), RGB(255, 92, 44), RGB(120, 150, 255), RGB(255, 176, 40), RGB(80, 226, 170),
        RGB(196, 110, 255), RGB(255, 70, 90), RGB(90, 210, 255), RGB(200, 232, 70), RGB(255, 140, 160)
    };
    br_see s;
    uint32_t now = plat_ms();
    int k;
    s.kick = p_clamp(core.see_kick, 0.0f, 1.2f);
    s.bass = p_clamp(core.see_v[SB_BASS], 0.0f, 1.0f);
    s.tick = p_clamp(core.see_v[SB_TICK], 0.0f, 1.0f);
    s.drip = p_clamp(core.see_v[SB_DRIP], 0.0f, 1.0f);
    s.drone = p_clamp(core.see_v[SB_DRONE], 0.0f, 1.0f);
    s.foot = p_clamp(core.see_foot * 2.2f, 0.0f, 1.0f);
    s.cut = cut();
    s.heat = p_clamp(s.cut ? core.heat : core.heat * core.crowd, 0.0f, 1.0f);
    s.lamp = light = s.cut ? light * 0.8f : s.kick;
    s.backs = core.back_n;
    s.ink = INK[ui.at];
    for (k = 0; k < SB_KEYS; k++) {
        float g = p_clamp(2.4f * core.glow[k], 0.0f, 1.0f);
        s.g[k] = g * (2.0f - g);
    }
    s.things = 0xFFFF;                   /* all sixteen, always; the sweat and the door are TENEMENT's */
    s.sweat = s.door = 0.0f;
    ui.bang_n = core.bang_n;             /* (the plastic's sweat: none of it is owed) */
    br_listen(&s, now);
    cv_begin(240, (uint32_t)hh, 0);
    br_draw(&s, now, hh, hh >= 200 ? (240 - hh) / 2 : hh >= 150 ? 22 : 40);
    cv_blit(0, (uint32_t)top);
    ui.drawn_at = plat_ms();
}

static void draw_room(int32_t top, int32_t hh)
{
    if (ui.bags)
        draw_plastic(top, hh);
    else
        draw_bears(top, hh);
}

/* ------------------------------------------------------- what is going on --- */
#define FOOT 48                          /* the words under the room while the beat is out */
#define FOOT_ON 16

/* in the dark: how many to go, how far along, and both other ways out. h: FOOT, over the dials 46 */
static void draw_cut(int32_t top, int32_t h)
{
    char t[48], *b;
    int left = sb_left(&core), need = want[C_BANGS], to_go = need - core.bangs, i;
    int32_t w;
    cv_begin(240, (uint32_t)h, C_BLACK);
    if (core.st == SB_COMING) {
        put_n(put_s(t, "THE KICK IN "), (left + 3) / 4, 0);
        cv_text(X0, 1, &FONT_B, t, HOT);
        for (i = 0; i < 4; i++)          /* four beats, going out */
            cv_rect(X0 + 57 * i, 21, 53, 7, i < (left + 3) / 4 ? HOT : C_LINE);
        cv_text(X0, 30, &FONT_XS, "IT LANDS ON THE ONE. KEEP BANGING", C_HI);
    } else {
        to_go = to_go < 1 ? 1 : to_go;
        b = put_s(t, core.bangs ? "" : "BANG THE WHITE KEYS: ");
        b = put_n(b, to_go, 0);
        put_s(b, core.bangs ? to_go == 1 ? " MORE BANG" : " MORE BANGS" : " TO GO");
        cv_text(X0, 1, &FONT_B, t, C_WHITE);
        if (ui.struck_at && since(ui.struck_at) < 900)
            cv_text(232 - text_w(&FONT_XS, SB_THING[core.bang_key]), 3, &FONT_XS, SB_THING[core.bang_key], C_GRAY);
        w = 224 * core.bangs / (need ? need : 1);
        cv_rect(X0, 21, 224, 7, C_LINE);
        cv_rect(X0, 21, w > 224 ? 224 : w, 7, HOT);
        put_time(put_s(t, "OR WAIT: BACK IN "), left);
        cv_text(X0, 30, &FONT_XS, t, C_HI);
        cv_text(232 - text_w(&FONT_XS, "PLAY: NOW"), 30, &FONT_XS, "PLAY: NOW", C_HI);
    }
    cv_blit(0, (uint32_t)top);
}

static void put_crowd(char *t)           /* what is left of them over the beat */
{
    int n = 16 * want[C_STAYS] - core.since;
    if (want_keep)
        put_s(t, "THE CROWD STAYS: REC");
    else if (core.crowd > 0.01f && n > 0)
        put_time(put_s(t, "CROWD: "), n);
    else
        t[0] = 0;
}

static void draw_foot(void)              /* one line under the whole room, while it plays */
{
    char t[48], u[48];
    cv_begin(240, FOOT_ON, C_BLACK);
    if (ui.turned >= 0) {
        put_value(put_s(put_name(t, ui.turned), "  "), ui.turned, want[ui.turned]);
        cv_text(X0, 1, &FONT_XS, t, C_WHITE);
    } else if (ui.note[0])
        cv_text(X0, 1, &FONT_XS, ui.note, C_WHITE);
    else {
        put_crowd(u);
        cv_text(X0, 1, &FONT_XS, "PLAY: CUT EVERYTHING", C_GRAY);
        cv_text(232 - text_w(&FONT_XS, u), 1, &FONT_XS, u, C_GRAY);
    }
    cv_blit(0, 240 - FOOT_ON);
}

/* ------------------------------------------------------------------ values --- */
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 134
#define Y_DIAL 180

static void draw_head(void)
{
    char t[48];
    const page_t *g = &PAGE[ui.page];
    int first = 0, n = pages(g->sect, &first), pg = ui.page - first;
    const char *btn = ui.save ? "SAVE" : SECT[g->sect];
    int32_t x;
    cv_begin(240, Y_PIC, C_BLACK);
    x = text_w(&FONT_XS, btn) + 8;
    cv_rect(X0, 1, x, 15, C_WHITE);
    cv_text(X0 + 4, 1, &FONT_XS, btn, C_BLACK);
    cv_text(X0 + x + 7, 0, &FONT_B, ui.save ? "KEEP THIS SOUND" : g->name, C_WHITE);
    if (ui.save)
        put_s(t, "THEN A BLACK KEY. SAVE AGAIN: NO");
    else if (n > 1)
        put_s(put_s(put_s(put_s(put_n(put_s(put_n(t, pg + 1, 0), " OF "), n, 0), ".  "), btn), " AGAIN: "), PAGE[first + (pg + 1) % n].name);
    else
        put_s(t, "TURN SELECT FOR MORE PAGES");
    cv_text(X0, Y_WHERE + 1, &FONT_XS, t, C_GRAY);
    if (ui.note[0]) {
        cv_rect(0, Y_WHERE, 240, Y_PIC - Y_WHERE, C_BLACK);
        cv_text(X0, Y_WHERE + 1, &FONT_XS, ui.note, C_WHITE);
    }
    cv_blit(0, 0);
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


/* why turning p is not heard, or NULL */
static const char *quiet(int p)
{
    int v = sb_voice_of(p);
    if (cut() && (v >= 0 || p == M_SHUDDER || p == P_SWING || p == P_PUSH || p == P_KEY))
        return "THE BEAT IS OUT: PLAY BRINGS IT BACK";
    if (!cut() && core.crowd < 0.02f && p >= O_LEVEL && p <= O_STOMP)
        return "NO CROWD NOW: PLAY, THEN BANG";
    if (SK_PAR[p].need && want[SK_PAR[p].need - 1] == SK_PAR[p].need_not)
        return p == K_TONE ? "SILENT NOW: TURN CLICK UP" : p == D_AGAIN ? "SILENT NOW: TURN ECHO UP" : "SILENT NOW: TURN THE CROWD UP";
    if (v >= 0 && SK_PAR[p].hi != 128 && !want[v == SB_KICK ? K_LEVEL : v == SB_BASS ? B_LEVEL : v == SB_TICK ? T_LEVEL : v == SB_DRIP ? D_LEVEL : v == SB_KNOCK ? N_LEVEL : G_LEVEL])
        return "ITS LEVEL IS AT 0";
    return 0;
}

static void draw_line(void)
{
    char t[72], *b;
    const char *s;
    if (cut() && ui.turned < 0 && !ui.save) {
        draw_cut(Y_LINE, Y_DIAL - Y_LINE);
        return;
    }
    cv_begin(240, Y_DIAL - Y_LINE, C_BLACK);
    if (ui.save)
        cv_text(X0, 8, &FONT_B, "PRESS A BLACK KEY", C_WHITE);
    else if (ui.turned >= 0) {
        b = put_s(put_name(t, ui.turned), "  ");
        put_value(b, ui.turned, want[ui.turned]);
        cv_text(X0, 1, &FONT_B, t, C_WHITE);
        s = quiet(ui.turned);
        wrap(X0, 17, 226, &FONT_XS, 14, s ? s : SK_PAR[ui.turned].say, s ? HOT : C_HI);
    } else {
        cv_text(X0, 2, &FONT_XS, PAGE[ui.page].say, C_HI);
        put_crowd(t);
        cv_text(X0, 19, &FONT_XS, "PLAY: CUT EVERYTHING", C_GRAY);
        cv_text(232 - text_w(&FONT_XS, t), 19, &FONT_XS, t, C_GRAY);
    }
    cv_blit(0, Y_LINE);
}

/* a value's place on its dial, 0..135 */
static int place(int p, float v)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi, k = 0.0f;
    if (SK_PAR[p].unit[0] == 'H')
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


static void draw_dials(void)
{
    char t[40];
    int k, i, r;
    cv_begin(240, 240 - Y_DIAL, C_BLACK);
    for (k = 0; k < 4; k++) {
        const char *l = PAGE[ui.page].k[k].label;
        int p = PAGE[ui.page].k[k].p, hot = ui.turned == p && l, at;
        int32_t cx = 30 + 60 * k;
        if (!l)
            continue;
        at = place(p, (float)want[p]);
        cv_text(cx - text_w(&FONT_T, l) / 2, 0, &FONT_T, l, hot ? C_WHITE : C_GRAY);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, i <= at ? (hot ? C_WHITE : C_HI) : C_LINE);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, C_WHITE);
        if (p == N_WHERE)
            put_n(t, want[p], 0);
        else
            put_value(t, p, want[p]);
        cv_text(cx - text_w(&FONT_XS, t) / 2, 44, &FONT_XS, t, want[p] == SK_PAR[p].def ? C_AMB : C_WHITE);   /* white: moved */
    }
    cv_blit(0, Y_DIAL);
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
    ui.at = set.at;
    ui.bags = (set.used & BAGS) != 0;
    br_init();
    ui.nz = 7u;
    ui.bare = 1;                         /* the first thing is the room */
    ui.redraw = 1;
    hang_plastic();
}

/* what the words on the screen hang on: when it changes they are written again */
static int32_t words(void)
{
    int32_t n = core.st * 7 + core.bangs * 31 + sb_left(&core) / 4 * 10007 + want_keep;
    n += core.st == SB_ON && core.crowd > 0.01f ? core.since / 4 * 131 + 1 : 0;
    return n + (ui.struck_at && since(ui.struck_at) < 900 ? 1000003 * (1 + core.bang_key) : 0);
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    int32_t seen;
    int full;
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
    if (!ui.bare && !ui.save && now - ui.touched_at > (cut() ? 3000u : 7000u)) {   /* the hand is gone: the room again */
        ui.bare = 1;
        ui.redraw = 1;
    }
    full = ui.bare || (ui.dark && cut());
    seen = words();
    if (full != ui.full || seen != ui.seen)
        ui.redraw = 1;
    ui.full = (uint8_t)full;
    ui.seen = seen;
    if (!ui.redraw && now - ui.drawn_at < 33u)
        return;
    if (full) {
        int foot = cut() ? FOOT : ui.bare == 2 && ui.turned < 0 && !ui.note[0] ? 0 : FOOT_ON;
        draw_room(0, 240 - foot);
        if (ui.redraw && foot == FOOT && ui.turned < 0 && !ui.note[0])
            draw_cut(240 - FOOT, FOOT);
        else if (ui.redraw && foot == FOOT) {
            draw_cut(240 - FOOT, FOOT);
            draw_foot();
        } else if (ui.redraw && foot)
            draw_foot();
    } else if (ui.redraw) {
        draw_head();
        if (ui.save)
            draw_save();
        else
            draw_room(Y_PIC, Y_LINE - Y_PIC);
        draw_line();
        draw_dials();
    } else if (!ui.save)
        draw_room(Y_PIC, Y_LINE - Y_PIC);
    ui.redraw = 0;
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name as the audio side has it; cut (0 it plays, 1 cut, 2 coming); bangs; left (16ths until the
 * kick if nobody bangs); since; crowd (%); full (the room has the screen); bare; page (from 1); at (the sound, from 1); edited; keep;
 * wide (words too wide for the screen, over every page); reach (how many values have a dial); sound, clips, bad as every sketch */
int app_expect(const char *what, int *got)
{
    int p, i, k, n = 0;
    char t[80];
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p];
            return 1;
        }
    if (!strcmp(what, "cut")) *got = core.st;
    else if (!strcmp(what, "bangs")) *got = core.bangs;
    else if (!strcmp(what, "left")) *got = sb_left(&core);
    else if (!strcmp(what, "since")) *got = core.since;
    else if (!strcmp(what, "crowd")) *got = (int)(100.0f * core.crowd);
    else if (!strcmp(what, "full")) *got = ui.full;
    else if (!strcmp(what, "bare")) *got = ui.bare;
    else if (!strcmp(what, "page")) *got = ui.page + 1;
    else if (!strcmp(what, "at")) *got = ui.at + 1;
    else if (!strcmp(what, "edited")) *got = ui.edited;
    else if (!strcmp(what, "keep")) *got = core.keep;
    else if (!strcmp(what, "bags")) *got = ui.bags;
    else if (!strcmp(what, "sound")) *got = (int)out_sound;
    else if (!strcmp(what, "clips")) *got = (int)out_clips;
    else if (!strcmp(what, "bad")) *got = (int)out_bad;
    else if (!strcmp(what, "wide")) {
        for (i = 0; i < NPAGE; i++) {
            int first = 0, c = pages(PAGE[i].sect, &first), pg = i - first;
            n += text_w(&FONT_XS, PAGE[i].say) > 228;
            put_s(put_s(put_s(put_s(put_n(put_s(put_n(t, pg + 1, 0), " OF "), c, 0), ".  "), SECT[PAGE[i].sect]), " AGAIN: "), PAGE[first + (pg + 1) % c].name);
            n += c > 1 && text_w(&FONT_XS, t) > 228;
            for (k = 0; k < 4; k++)
                if (PAGE[i].k[k].label) {
                    p = PAGE[i].k[k].p;
                    n += text_w(&FONT_T, PAGE[i].k[k].label) > 58;
                    put_value(t, p, SK_PAR[p].hi);
                    n += p != N_WHERE && text_w(&FONT_XS, t) > 60;
                    put_value(put_s(put_name(t, p), "  "), p, SK_PAR[p].hi);
                    n += text_w(&FONT_B, t) > 230;
                }
        }
        *got = n;
    } else if (!strcmp(what, "reach")) {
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
