/* SPDX-License-Identifier: MPL-2.0 */
/* TIME MACHINE // FM-1: the app around the sound core (dsp/tm_core.c).
 * It plays by itself from power-on. For now one page, FIELD: K1 DEPTH, K2 HEAT, K3 SPIN, K4 SEED; the screen shows
 * the five state values, the plate (the pad's thirteen notes and how much life each has left), the time since the
 * last touch and the processor's load. SAVE keeps the knobs. The other pages, the keys and the arc are to come.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope. */
#include "fastmath.h"
#include "tm_core.h"

#define SR 44100.0f

#define SET_MAGIC 0x544D4131u            /* "TMA1": the settings record; another magic loads defaults */
typedef struct {
    uint32_t magic;
    uint16_t seed;                       /* 1 .. 999 */
    uint8_t depth, heat;                 /* 0 .. 100, 50 in the middle */
    int8_t spin;                         /* -8 .. 8: the drift at 2^(spin / 4) of its speed */
    uint8_t rsv[3];
} settings_t;
static settings_t set;
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */

/* ----------------------------------------------------------------- sound --- */
/* The engine belongs to the audio interrupt. The main loop leaves what it wants in these; app_render takes them at
 * the start of a block, and leaves what the screen shows in the others. */
static tm_engine eng;
static volatile float want_depth = 0.5f, want_heat = 0.5f, want_spin = 0.5f;
static volatile uint8_t want_touch;      /* a hand was here since the last block */
static float space_mem[TM_SPACE_FLOATS] PLAT_POOL;   /* the delay, the cavern and the rumble live in the pool */
static volatile uint32_t want_seed;      /* a seed to start from, 0: none */
static volatile uint8_t muted;           /* app_panic: silence */
static volatile uint32_t seen_kicks, seen_bar;
static volatile uint8_t seen_ev, seen_cell;   /* the plate's last move (TM_EV_*) and its cell */
static float gain_now;                   /* glides to MASTER: no step at a block's edge */

static void wants_from_settings(void)
{
    want_depth = (float)set.depth * 0.01f;
    want_heat = (float)set.heat * 0.01f;
    want_spin = 0.5f + (float)set.spin * (1.0f / 16.0f);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static float bl[APP_BLOCK], br[APP_BLOCK];
    float gain = muted ? 0.0f : (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;
    uint32_t i, seed = want_seed;
    tm_event ev;
    if (n > APP_BLOCK)
        n = APP_BLOCK;
    if (seed) {
        want_seed = 0;
        tm_reseed(&eng, seed);
    }
    tm_set(&eng, TM_P_DEPTH, want_depth);
    tm_set(&eng, TM_P_HEAT, want_heat);
    tm_set(&eng, TM_P_SPIN, want_spin);
    if (want_touch) {
        want_touch = 0;
        tm_touch(&eng);
    }
    tm_render(&eng, bl, br, (int)n);
    while (tm_poll(&eng, &ev)) {
        if (ev.type == TM_EV_KICK)
            seen_kicks++;
        else if (ev.type == TM_EV_SEED || ev.type == TM_EV_ECHO || ev.type == TM_EV_MUTATE) {
            seen_cell = ev.a;
            seen_ev = ev.type;
        }
    }
    seen_bar = eng.step / 16u;
    for (i = 0; i < n; i++) {
        gain_now += (gain - gain_now) * 0.004f;
        lr[2 * i] = (int32_t)(bl[i] * gain_now);
        lr[2 * i + 1] = (int32_t)(br[i] * gain_now);
    }
}

void app_panic(void) { muted = 1; }

/* --------------------------------------------------------------- settings --- */
static void settings_defaults(void)
{
    set.magic = SET_MAGIC;
    set.seed = 1;
    set.depth = 50;
    set.heat = 50;
    set.spin = 0;
    set.rsv[0] = set.rsv[1] = set.rsv[2] = 0;
}

void app_init(void)
{
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC
        || set.seed < 1u || set.seed > 999u || set.depth > 100u || set.heat > 100u || set.spin < -8 || set.spin > 8)
        settings_defaults();
    wants_from_settings();
    tm_init(&eng, SR, set.seed);
    tm_space(&eng, space_mem, TM_SPACE_FLOATS);
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint32_t btn;                        /* held at the last input */
    uint32_t touched_at;                 /* the last time a hand was here: the arc counts from it */
    uint32_t kicks, kick_at;             /* the kicks seen, and when the last one came: PLAY blinks */
    uint32_t drawn_at;
    uint8_t redraw;
} ui;

static const char *const STATE_NAME[TM_NSTATE] = {"ENERGY", "DENSITY", "TENSION", "MEMORY", "ITCH"};
static const char *const KNOB_NAME[4] = {"DEPTH", "HEAT", "SPIN", "SEED"};

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

static void knob_text(uint32_t k, char *t)
{
    if (k == 2u && set.spin > 0) {
        t[0] = '+';
        int_text(set.spin, t + 1);
    } else
        int_text(k == 0u ? set.depth : k == 1u ? set.heat : k == 2u ? set.spin : set.seed, t);
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

/* a screen reader that has just started listening (or asks) hears the whole screen */
static void speak(void)
{
    char t[96], v[8];
    uint32_t k;
    if (ann_on() && ann_where()) {
        t[0] = 0;
        text_cat(t, APP_NAME ".");
        for (k = 0; k < 4u; k++) {
            text_cat(t, " ");
            text_cat(t, KNOB_NAME[k]);
            text_cat(t, " ");
            knob_text(k, v);
            text_cat(t, v);
            text_cat(t, ".");
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

static void knob_turned(uint32_t k, int32_t e)
{
    char t[8];
    int32_t was, now;
    if (k == 0u) {
        was = set.depth;
        set.depth = (uint8_t)(now = clamp(was + 2 * e, 0, 100));
    } else if (k == 1u) {
        was = set.heat;
        set.heat = (uint8_t)(now = clamp(was + 2 * e, 0, 100));
    } else if (k == 2u) {
        was = set.spin;
        set.spin = (int8_t)(now = clamp(was + e, -8, 8));
    } else {
        was = set.seed;
        set.seed = (uint16_t)(now = clamp(was + e, 1, 999));
        if (now != was)
            want_seed = (uint32_t)now;
    }
    ui.touched_at = plat_ms();               /* a hand was here, whether or not the knob had room left */
    want_touch = 1;
    if (now != was) {
        set_dirty = 1;
        wants_from_settings();
    }
    knob_text(k, t);
    app_say(KNOB_NAME[k], t);
}

static void input(void)
{
    uint32_t btn = plat_buttons(), k, now = plat_ms();
    int32_t e;
    for (k = 0; k < 4u; k++)
        if ((e = plat_enc((int)(EN_K1 + k))) != 0)
            knob_turned(k, e);
    if ((btn >> B_SAVE & 1u) && !(ui.btn >> B_SAVE & 1u)) {
        if (plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0) {
            set_dirty = 0;
            app_say("SAVED", "");
        } else
            app_say("SAVE", "FAILED");
    }
    if (seen_kicks != ui.kicks) {
        ui.kicks = seen_kicks;
        ui.kick_at = now;
    }
    ui.btn = btn;
    plat_glow(1);
    plat_leds((set_dirty ? 1u << B_SAVE : 0u) | (ui.kick_at && now - ui.kick_at < 70u ? 1u << B_PLAY : 0u), 0u);
}

void app_input_only(void) { input(); }

static void note_name(int32_t note, char *b)
{
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char o[12];
    b[0] = 0;
    text_cat(b, N[note % 12]);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

static void draw(void)
{
    char t[24], u[12];
    uint32_t i, now = plat_ms(), since = (now - ui.touched_at) / 1000u;
    int32_t x, bat = plat_battery();

    /* the header: the name, the time since the last touch and the battery; or a message for a moment */
    cv_begin(240, 32, C_BLACK);
    if (now < ui.msg_until) {
        x = cv_text(10, 6, &FONT_B, ui.msg[0], C_WHITE);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], C_HI);
    } else {
        cv_text(10, 6, &FONT_B, APP_NAME, C_WHITE);
        int_text((int32_t)(since / 60u), t);
        text_cat(t, since % 60u < 10u ? ":0" : ":");
        int_text((int32_t)(since % 60u), u);
        text_cat(t, u);
        cv_text(196 - text_w(&FONT_XS, t), 10, &FONT_XS, t, C_HI);
        for (i = 0; i < 4u; i++)             /* battery: four bars, all lit on USB power */
            cv_rect(204 + (int32_t)i * 7, 12, 5, 8, bat >= 4 || (int32_t)i <= bat ? C_GRAY : C_LINE);
    }
    cv_blit(0, 0);

    /* the five state values, the plate under them, then the knobs */
    cv_begin(240, 144, C_BLACK);
    for (i = 0; i < TM_NSTATE; i++) {
        int32_t y = 2 + (int32_t)i * 15, w = (int32_t)(eng.state[i] * 150.0f);
        cv_text(10, y, &FONT_XS, STATE_NAME[i], C_GRAY);
        cv_rect(80, y + 3, 150, 6, C_LINE);
        cv_rect(80, y + 3, w, 6, i == TM_ITCH ? C_AMB : C_HI);
    }
    for (i = 0; i < TM_NCELL; i++) {         /* a cell fills from the bottom with the life it has left */
        int32_t cx = 10 + (int32_t)i * 17, h = (int32_t)(eng.life[i] * 20.0f);
        cv_rect(cx, 82, 14, 20, C_LINE);
        if (h > 0)
            cv_rect(cx, 102 - h, 14, h, C_HI);
    }
    for (i = 0; i < 4u; i++) {
        x = 10 + (int32_t)i * 58;
        cv_text(x, 112, &FONT_XS, KNOB_NAME[i], C_GRAY);
        knob_text(i, t);
        cv_text(x, 126, &FONT_XS, t, C_WHITE);
    }
    cv_blit(0, 36);

    /* the foot: the bar, the plate's last move, the processor's load */
    cv_begin(240, 56, C_BLACK);
    cv_text(10, 4, &FONT_XS, "BAR", C_GRAY);
    int_text((int32_t)seen_bar + 1, t);
    cv_text(40, 4, &FONT_XS, t, C_HI);
    if (seen_ev) {
        static const char *const MOVE[] = {"SEED", "ECHO", "MUTATE"};
        cv_text(90, 4, &FONT_XS, MOVE[seen_ev - TM_EV_SEED], C_GRAY);
        note_name(tm_cell_note(seen_cell), t);
        cv_text(146, 4, &FONT_XS, t, C_HI);
    }
    int_text((int32_t)plat_cpu_pct(), t);
    text_cat(t, "%");
    cv_text(230 - text_w(&FONT_XS, t), 4, &FONT_XS, t, C_DIM);
    cv_blit(0, 184);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.touched_at = plat_ms();
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms();
    input();
    speak();
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (now - ui.drawn_at >= 100u)           /* the values drift: ten pictures a second are plenty */
        ui.redraw = 1;
    if (ui.redraw) {
        ui.redraw = 0;
        ui.drawn_at = now;
        draw();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "seed"))
        *got = set.seed;
    else if (!strcmp(what, "depth"))
        *got = set.depth;
    else if (!strcmp(what, "heat"))
        *got = set.heat;
    else if (!strcmp(what, "spin"))
        *got = set.spin;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "kicking"))       /* 1: a kick has played */
        *got = seen_kicks > 0u;
    else if (!strcmp(what, "sounding"))      /* 1: the plate has a living note */
        *got = tm_cells_alive(&eng) != 0u;
    else if (!strcmp(what, "bar"))
        *got = (int)seen_bar;
    else
        return 0;
    return 1;
}
#endif
