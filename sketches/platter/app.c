/* SPDX-License-Identifier: MPL-2.0 */
/* PLATTER's app. Left alone, the screen is the record from above and nothing else: eight hairline rings, each drawn from the sound that is in
 * it, the needle at the top. A hand on the record brings the eye down to the needle: the slower it goes the closer, until the ring is a
 * line and the kick is a wave on it. There is no other drawing of the kick; it is the ring's own bytes.
 *   BLACK 1-6, held   a hand on the record: half speed, a quarter, a sixteenth (the red line), nearly still, spun back, pushed on.
 *                     Let go: it comes back on the one
 *   BLACK 7-11        five records
 *   WHITE KEYS        the sixteen slices of a turn. Held, the needle is in that slice instead, and the ring keeps it
 *   ARP               the ring as it was cut
 *   SELECT            the needle to an older ring, or a newer: it goes round and round there, and no new bars are cut
 *   REC               new bars again; or stop here
 *   PLAY              the motor off; on: back on the one
 *   OCT               16, 33, 45. ALGO: the pitch fader. EDIT: another side
 *   PRESET, SEL       from sound to sound: KICK RUMBLE MURK TICK PING DUST. ENV: its values
 *   HOME the levels, LFO the tides, FX needle and room, SEQ what a white key does, GLO the deck; again for the next page
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start.
 * The dials, the words, the speed of a spun knob: from sketches/gnomon/app.c by way of sketches/sinewall/app.c. */
#include "fastmath.h"

#define NP SK_DEEP
#define NHAND 6                          /* the black keys that are a hand */

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

static volatile int16_t want[NP];        /* the main loop's values */
static volatile int16_t applied[NP];     /* what the audio side last sent the core */
static volatile int32_t want_hand, want_motor = 1;
/* what a hand did, in order, on its way to the core: a white key down (0..15), up (16..31), and these */
enum { Q_UP = 16, Q_OLDER = 32, Q_NEWER, Q_HEAL, Q_CUT, Q_STAY };
#define NQ 16u
static volatile uint8_t q_do[NQ];
static volatile uint32_t q_in, q_out;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad, hush;
static float gain_now;

/* ------------------------------------------------------------------- pages --- */
static const char *const VOICE[PL_VOICES] = { "KICK", "RUMBLE", "MURK", "TICK", "PING", "DUST" };
static const uint8_t LEVELS[PL_VOICES] = { P_KICK, P_RUMBLE, P_MURK, P_TICK, P_PING, P_DUST };
typedef struct { uint8_t btn; int8_t voice; const char *name; struct { uint8_t p; const char *label; } k[4]; } page_t;
#define NONE { 0, 0 }
static const page_t PAGE[] = {
    { B_HOME, -1, "LEVELS", { { P_KICK, "KICK" }, { P_RUMBLE, "RUMBLE" }, { P_MURK, "MURK" }, { P_TICK, "TICK" } } },
    { B_HOME, -1, "THE REST", { { P_PING, "PING" }, { P_DUST, "DUST" }, { N_TONE, "NEEDLE" }, { S_SQUEEZE, "SQUEEZE" } } },
    { B_ENV, PL_KICK, "KICK", { { K_TOP, "TOP" }, { K_REST, "REST" }, { K_DROP, "DROP" }, { K_LENGTH, "LENGTH" } } },
    { B_ENV, PL_KICK, "KICK", { { K_CLICK, "CLICK" }, { K_DRIVE, "DRIVE" }, { K_HITS, "HITS" }, { K_TURN, "TURN" } } },
    { B_ENV, PL_RUMBLE, "RUMBLE", { { R_TONE, "TONE" }, { R_SWELL, "SWELL" }, { R_GRIT, "GRIT" }, { R_WIDTH, "WIDTH" } } },
    { B_ENV, PL_MURK, "MURK", { { M_TUNE, "TUNE" }, { M_TONE, "TONE" }, { M_RESO, "RESO" }, { M_LENGTH, "LENGTH" } } },
    { B_ENV, PL_MURK, "MURK", { { M_HITS, "HITS" }, { M_TURN, "TURN" }, { M_MOVES, "MOVES" }, { M_TIDE, "TIDE" } } },
    { B_ENV, PL_TICK, "TICK", { { T_TONE, "TONE" }, { T_LENGTH, "LENGTH" }, { T_ACCENT, "ACCENT" }, { T_TIDE, "TIDE" } } },
    { B_ENV, PL_TICK, "TICK", { { T_HITS, "HITS" }, { T_TURN, "TURN" }, { C_SWING, "SWING" }, NONE } },
    { B_ENV, PL_PING, "PING", { { I_TUNE, "TUNE" }, { I_METAL, "METAL" }, { I_LENGTH, "LENGTH" }, { I_TIDE, "TIDE" } } },
    { B_ENV, PL_PING, "PING", { { I_HITS, "HITS" }, { I_TURN, "TURN" }, NONE, NONE } },
    { B_ENV, PL_DUST, "DUST", { { D_HISS, "HISS" }, { D_COUNT, "SPECKS" }, NONE, NONE } },
    { B_LFO, -1, "TIDES", { { M_TIDE, "MURK" }, { T_TIDE, "TICK" }, { I_TIDE, "PING" }, { C_DRIFT, "DRIFT" } } },
    { B_FX, -1, "NEEDLE", { { N_TONE, "TONE" }, { N_SECOND, "SECOND" }, { N_BEHIND, "BEHIND" }, { N_WARP, "WARP" } } },
    { B_FX, -1, "ROOM", { { E_LEVEL, "ECHO" }, { E_TIME, "TIME" }, { E_BACK, "AGAIN" }, { E_TONE, "TONE" } } },
    { B_SEQ, -1, "CUTTING", { { C_MODE, "A KEY" }, { C_FLOOR, "FLOOR" }, { C_SWING, "SWING" }, { C_DRIFT, "DRIFT" } } },
    { B_GLO, -1, "DECK", { { S_RPM, "SPEED" }, { S_PITCH, "PITCH" }, { S_SQUEEZE, "SQUEEZE" }, { S_SIDE, "SIDE" } } },
    { B_GLO, -1, "HAND", { { S_DOWN, "DRAG" }, { S_UP, "RUN-UP" }, { S_PUSH, "SHOVE" }, NONE } },
};
#define NPAGE ((int)(sizeof PAGE / sizeof PAGE[0]))
#define X0 8
#define RED RGB(255, 40, 60)

static struct {
    int32_t btn_at, page, voice;         /* the button whose page is up, which of its pages, the sound in hand */
    uint32_t drawn_at, touched_at, turned_at, note_at, btn, keys, spun_at;
    int32_t turned, spun, mid;           /* the value being turned, or -1; for quick; the value a spin has stopped in the middle of */
    float speed, owed;
    int32_t at;                          /* the record that is on */
    uint8_t edited, redraw, bare, hinted;   /* bare: the picture has the whole screen */
    char note[34];
    float z, cur;                        /* how close the eye is, 0..1; the ring it follows */
} ui;

void app_init(void)
{
    int p;
    sk_init(&core, 1u, sk_mem);
    for (p = 0; p < NP; p++)
        want[p] = applied[p] = SK_PAR[p].def;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int p;
    for (p = 0; p < NP; p++) {
        int16_t x = want[p];
        if (x != applied[p]) {
            applied[p] = x;
            sk_deep(&core, p, x);
        }
    }
    while (q_out != q_in) {
        uint8_t h = q_do[q_out % NQ];
        q_out++;
        if (h < Q_OLDER)
            pl_key(&core, h & 15, h < Q_UP);
        else if (h == Q_OLDER || h == Q_NEWER)
            pl_ring(&core, h == Q_NEWER ? 1 : -1);
        else if (h == Q_HEAL)
            pl_heal(&core);
        else
            pl_lathe(&core, h == Q_CUT);
    }
    pl_drag(&core, want_hand);
    pl_motor(&core, want_motor);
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

static char *put_value(char *b, int p, int v)
{
    static const char *const PLAYS[CUTS] = { "ON", "AGAIN", "BACKWARDS" }, *const TURNS[3] = { "16", "33", "45" };
    if (p == C_MODE)
        return put_s(b, PLAYS[v]);
    if (p == S_RPM)
        return put_s(b, TURNS[v]);
    b = put_n(b, v, SK_PAR[p].dec);
    if (SK_PAR[p].unit[0] == '/')
        return put_s(b, SK_PAR[p].unit);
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

static int32_t beats(void)               /* a minute */
{
    static const float RPM[3] = { 0.5f, 1.0f, 1.35f };
    return (int32_t)(133.3333f * RPM[want[S_RPM]] * (1.0f + 0.001f * (float)want[S_PITCH]) + 0.5f);
}

static void note_speed(void)
{
    static const char *const T[3] = { "16 TURNS, ", "33 TURNS, ", "45 TURNS, " };
    char t[20];
    put_s(put_n(t, beats(), 0), " BEATS");
    note(T[want[S_RPM]], t);
}

/* ------------------------------------------------------------------- hands --- */
static int page_at(int btn, int page, int *n)
{
    int i, at = -1, c = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].btn == btn && (PAGE[i].voice < 0 || PAGE[i].voice == ui.voice) && c++ == page)
            at = i;
    if (n)
        *n = c;
    return at;
}

static void go(int btn, int page)
{
    ui.btn_at = btn;
    ui.page = page;
    ui.turned = -1;
    ui.redraw = 1;
    app_say(PAGE[page_at(btn, page, 0)].name, "");
}

static void to_voice(int v)
{
    ui.voice = v < 0 ? 0 : v >= PL_VOICES ? PL_VOICES - 1 : v;
    go(B_ENV, 0);
}

static void put_on_record(int k)
{
    int p;
    for (p = 0; p < NP; p++)
        want[p] = (int16_t)pl_sound(k, p);
    ui.at = k;
    ui.edited = 0;
    note(PL_SOUND[k], "");
}

static void send(int h)
{
    if (q_in - q_out < NQ) {
        *(volatile uint8_t *)&q_do[q_in % NQ] = (uint8_t)h;
        q_in++;
    }
}

static void set_to(int p, int v)
{
    want[p] = (int16_t)(v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v);
    ui.edited = 1;
}

static void button(int b)
{
    int n;
    ui.redraw = 1;
    switch (b) {
    case B_HOME: case B_ENV: case B_LFO: case B_FX: case B_SEQ: case B_GLO:
        (void)page_at(b, 0, &n);
        go(b, ui.btn_at == b && !ui.bare ? (ui.page + 1) % n : 0);   /* from the picture: the page that was there first */
        break;
    case B_SEL: to_voice((ui.voice + 1) % PL_VOICES); break;
    case B_PLAY:
        want_motor = !want_motor;
        note(want_motor ? "ROUND TO THE ONE" : "THE MOTOR IS OFF", "");
        break;
    case B_REC:
        send(core.cutting ? Q_STAY : Q_CUT);
        note(core.cutting ? "THIS BAR, ROUND AND ROUND" : "NEW BARS AGAIN", "");
        break;
    case B_ARP: send(Q_HEAL); note("AS IT WAS CUT", ""); break;
    case B_EDIT:
        set_to(S_SIDE, (want[S_SIDE] + 1) % 100);
        note_n("SIDE ", want[S_SIDE] + 1);
        break;
    case B_OCTDN: case B_OCTUP:
        set_to(S_RPM, want[S_RPM] + (b == B_OCTUP ? 1 : -1));
        note_speed();
        break;
    case B_SAVE: note("NOTHING IS KEPT YET", ""); break;
    default: break;
    }
}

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
        v = pl_step(p, v, 1);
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
    int at = page_at(ui.btn_at, ui.page, 0), p, v;
    char t[48], u[32];
    if (at < 0 || !PAGE[at].k[k].label) {
        note("NO DIAL ON THIS KNOB", "");
        return;
    }
    p = PAGE[at].k[k].p;
    if (p == ui.spun && plat_ms() - ui.spun_at > 150u)
        ui.mid = 0;
    v = pl_step(p, want[p], quick(p, e));
    if (p == ui.mid && !want[p])
        return;                          /* still the spin that stopped in the middle */
    ui.mid = 0;
    if (SK_PAR[p].lo < 0 && ((v < 0 && want[p] > 0) || (v > 0 && want[p] < 0)))
        v = 0, ui.mid = p;               /* a spin stops in the middle, until the hand rests */
    ui.turned = p;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    if (v == want[p])
        return;
    set_to(p, v);
    put_name(t, p);
    put_value(u, p, v);
    app_say(t, u);
}

static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;

static void lights(void)
{
    uint32_t lit = 1u << ui.btn_at, keys = 0, dim = 0;
    int k, s = shown_step;
    if (want_motor && s >= 0 && s % 4 == 0)
        lit |= 1u << B_PLAY;
    if (core.cutting)
        lit |= 1u << B_REC;
    for (k = 0; k < 16; k++) {           /* the needle goes over the keys; the slices that are others glow */
        int e = core.cut[core.ring][k];
        if (e)
            dim |= 1u << WHITE[k];
        if (k == s)
            keys |= 1u << WHITE[e ? e & 15 : k];
    }
    for (k = 0; k < 11; k++) {
        if (k < NHAND ? want_hand == k + 1 : ui.at == k - NHAND)
            keys |= 1u << BLACK[k];
        else
            dim |= 1u << BLACK[k];
    }
    plat_lights(lit, keys, (1u << NB) - 1u, dim, 1);
}

static void input(void)
{
    static const char *const HAND[NHAND] = { "HALF SPEED", "A QUARTER", "THE RED LINE", "NEARLY STILL", "SPUN BACK", "PUSHED ON" };
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys, up = ui.keys & ~keys, now = plat_ms();
    int32_t e;
    int k, h, any = 0;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u) {
            button(k);
            /* what is about the record is seen on the record */
            any |= !(k == B_PLAY || k == B_REC || k == B_ARP || k == B_EDIT || k == B_OCTDN || k == B_OCTUP);
        }
    if ((e = plat_enc(EN_SELECT)) != 0) {
        send(e > 0 ? Q_NEWER : Q_OLDER);
        note(e > 0 ? "A NEWER RING" : "AN OLDER RING", "");
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {
        set_to(S_PITCH, pl_step(S_PITCH, want[S_PITCH], e));
        note_speed();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        to_voice(ui.voice + (e > 0 ? 1 : -1));
        any = 1;
    }
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0) {
            turn(k, e);
            any = 1;
        }
    for (k = 0; k < 16; k++) {
        if (down >> WHITE[k] & 1u)
            send(k);
        if (up >> WHITE[k] & 1u)
            send(Q_UP + k);
    }
    for (k = 0; k < 11; k++)
        if (down >> BLACK[k] & 1u) {
            if (k < NHAND) {
                want_hand = k + 1;
                ui.bare = 1;             /* this is what the picture is for */
                app_say(HAND[k], "");
            } else
                put_on_record(k - NHAND);
        }
    if ((h = want_hand) != 0 && !(keys >> BLACK[h - 1] & 1u)) {   /* let go: another that is still down, or nothing */
        for (h = NHAND; h > 0 && !(keys >> BLACK[h - 1] & 1u); h--)
            ;
        want_hand = h;
    }
    if (any) {
        ui.touched_at = now;
        if (ui.bare)
            ui.redraw = 1;
        ui.bare = 0;
        ui.hinted = 1;
    }
    lights();
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------------- picture --- */
static int32_t pic_y, pic_h;             /* the rows of the picture that the canvas holds now */

/* a point of light between the pixels; where two meet the brighter stays */
static void lit_px(int32_t x, int32_t y, float g, int red)
{
    uint16_t *q, c;
    int32_t v;
    y -= pic_y;
    if (x < 0 || x >= 240 || y < 0 || y >= pic_h)
        return;
    v = (int32_t)(63.0f * (g > 1.0f ? 1.0f : g) + 0.5f);
    q = &cv_px[y * 240 + x];
    c = swap16(*q);
    if (v <= 2 * (c >> 11))
        return;
    c = red ? (uint16_t)((v >> 1) << 11 | (v * 10 >> 6) << 5 | v * 7 >> 6) : (uint16_t)((v >> 1) << 11 | v << 5 | v >> 1);
    *q = swap16(c);
}

static void point(float x, float y, float g, int red)
{
    int32_t a = (int32_t)(x + 64.0f) - 64, b = (int32_t)(y + 1024.0f) - 1024;
    float u = x - (float)a, v = y - (float)b;
    lit_px(a, b, g * (1.0f - u) * (1.0f - v), red);
    lit_px(a + 1, b, g * u * (1.0f - v), red);
    lit_px(a, b + 1, g * (1.0f - u) * v, red);
    lit_px(a + 1, b + 1, g * u * v, red);
}

static void hair(float x0, float y0, float x1, float y1, float g, int red)
{
    float dx = x1 - x0, dy = y1 - y0, l = dx < 0.0f ? -dx : dx, m = dy < 0.0f ? -dy : dy, lo = y0 < y1 ? y0 : y1;
    int32_t n, i;
    if (lo > (float)(pic_y + pic_h) || lo + m < (float)(pic_y - 1))
        return;
    n = (int32_t)(1.4f * (l > m ? l : m)) + 1;
    n = n > 400 ? 400 : n;
    l = 1.0f / (float)n;
    for (i = 0; i < n; i++)
        point(x0 + dx * l * (float)i, y0 + dy * l * (float)i, g, red);
}

static float mix(float a, float b, float t) { return a + (b - a) * t; }

#define BINS 260
static struct {                          /* one picture, worked out before its two halves are drawn */
    int32_t n, wide, first, at;          /* bins; ring samples in each; where the first begins; the needle */
    float sn[BINS], cs[BINS], bend, top, gap, amp, amp1;
    int32_t l_pos, ring, cutting;
} pic;

static void look(float z, int32_t hh)    /* z 0: from above. 1: at the needle */
{
    float r0 = (float)hh * mix(0.4417f, 0.1917f, ui.cur * (1.0f / 7.0f)), k = (float)hh * (1.0f / 240.0f), px, all;
    int i;
    pic.bend = r0 * p_exp2(z * (10.255f - fm_log2f(r0)));   /* the ring's own radius on the screen: at the end 1222, 1/32 of a turn across */
    pic.top = mix(0.5f * (float)hh - r0, 0.5f * (float)hh, z * z * (3.0f - 2.0f * z));
    pic.gap = k * mix(8.57f, 27.0f, z);
    pic.amp = k * mix(4.5f, 13.0f, z);
    pic.amp1 = k * mix(7.0f, 105.0f, z * z);
    /* how much of a turn can be seen: all of it, or until the innermost ring leaves by the sides */
    px = pic.bend - (7.0f - ui.cur) * pic.gap;
    all = px < 135.0f ? 0.5f : 120.0f / px;
    all = px < 135.0f ? 0.5f : 1.12f * all * (1.0f + all * all * (0.1667f + 0.22f * all * all)) * (1.0f / 6.2831853f) + 0.002f;
    all = 2.0f * (float)PL_RING * (all > 0.5f ? 0.5f : all);   /* ring samples from side to side */
    pic.wide = 1;
    while (pic.wide < 128 && (all > (float)((BINS - 4) * pic.wide) || pic.bend * (6.2831853f / (float)PL_RING) * (float)pic.wide < 1.4f))
        pic.wide <<= 1;
    pic.n = (int32_t)all / pic.wide;
    pic.at = core.at;
    pic.ring = core.ring;
    pic.l_pos = core.l_pos;
    pic.cutting = core.cutting;
    pic.first = (pic.at - pic.n * pic.wide / 2) & ~(pic.wide - 1);   /* the bins stay where they are in the groove: nothing shimmers */
    for (i = 0; i <= pic.n; i++) {
        uint32_t ph = (uint32_t)(pic.first + i * pic.wide + pic.wide / 2 - pic.at) << (32 - PL_BITS);
        pic.sn[i] = -p_sin(ph);          /* it turns as a record does: what is to come is on the left */
        pic.cs[i] = p_sin(ph + 0x40000000u);
    }
}

/* ring r where the needle reads it at this place: with what has been cut again, and past the bar's end the bar that follows */
static int32_t groove_at(int r, int mine, int32_t a, int plain, int *other)
{
    int e;
    int32_t i = a & PL_MASK;
    *other = 0;
    if (!mine)
        return r * PL_RING + i;
    if (pic.cutting && pic.n * pic.wide < PL_RING / 2 && a >> PL_BITS != pic.at >> PL_BITS)
        r = a >> PL_BITS <= pic.l_pos >> PL_BITS ? core.seq[a >> PL_BITS & 15] : (r + 1) & (PL_RINGS - 1);
    e = core.cut[r][i >> PL_SBITS];
    if (e && !plain) {
        *other = 1;
        i &= PL_STEP - 1;
        i = (e & 15) * PL_STEP + (e & 16 ? PL_STEP - 1 - i : i);
    }
    return r * PL_RING + i;
}

/* plain: the needle's ring as it was cut, under what a hand has cut again: with cut.floor up, that is where the low end still is */
static void draw_ring(int r, float z, int plain)
{
    int mine = r == pic.ring, i, other;
    int age = pl_age(&core, r), cut = age == 0 || (core.full >> r & 1);
    float away = (ui.cur - (float)r) * pic.gap, rad = pic.bend + away, amp = mine ? pic.amp1 : pic.amp, g = cut ? 0.56f - 0.04f * (float)age : 0.12f;
    float lx = 0.0f, ly = 0.0f, cy = pic.top + pic.bend;
    int32_t hop = pic.wide > 16 ? pic.wide / 16 : 1;
    if (pic.top - away > (float)(pic_y + pic_h) + amp && z > 0.5f)
        return;
    if (z > 0.0f && !mine)
        g *= mix(1.0f, 0.62f, z);
    for (i = 0; i <= pic.n; i++) {
        int32_t a = pic.first + i * pic.wide, j;
        const int8_t *q = core.groove + groove_at(r, mine, a, plain, &other);
        float lo = 2.0f, hi = -2.0f, m, x, y;
        int red = mine && !other && (!pic.cutting || a < pic.l_pos), was = mine && pic.cutting && a >= pic.l_pos;
        float b = mine ? was ? 0.2f : plain ? 0.6f : 1.35f : g;
        for (j = 0; j < pic.wide; j += hop) {
            float v = core.dec[128 + q[j]];
            lo = v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        m = rad + amp * 0.5f * (lo + hi);
        x = 120.0f + pic.sn[i] * m;
        y = cy - pic.cs[i] * m;
        if (x > -20.0f && x < 260.0f) {
            if (i)
                hair(lx, ly, x, y, b, red);
            if ((hi - lo) * amp > 1.2f)
                hair(120.0f + pic.sn[i] * (rad + amp * lo), cy - pic.cs[i] * (rad + amp * lo), 120.0f + pic.sn[i] * (rad + amp * hi),
                     cy - pic.cs[i] * (rad + amp * hi), b, red);
        }
        lx = x;
        ly = y;
    }
}

static void draw_picture(int32_t top, int32_t hh)
{
    float d = core.drag < 0.0f ? -core.drag : core.drag, z = 0.0f, y;
    int32_t h0;
    int r;
    if (core.hand || !want_motor || core.landing)
        z = d < 0.0625f ? 1.0f : d < 1.0f ? -0.25f * fm_log2f(d) : 0.0f;
    ui.z += (z - ui.z) * 0.22f;
    ui.z = ui.z < 0.004f ? 0.0f : ui.z;
    ui.cur += ((float)core.ring - ui.cur) * 0.3f;
    look(hh < 240 && ui.z < 0.42f ? 0.42f : ui.z, hh);
    for (h0 = 0; h0 < hh; h0 += 120) {
        pic_y = h0;
        pic_h = hh - h0 < 120 ? hh - h0 : 120;
        cv_begin(240, (uint32_t)pic_h, C_BLACK);
        for (r = 0; r < PL_RINGS; r++)
            if (r != pic.ring)
                draw_ring(r, ui.z, 0);
        for (r = 0; r < 16 && !core.cut[pic.ring][r]; r++)
            ;
        if (r < 16)
            draw_ring(pic.ring, ui.z, 1);
        draw_ring(pic.ring, ui.z, 0);
        y = pic.top - pic.amp1 * core.heard;   /* the needle, on what it is reading */
        for (r = 0; r < 25; r++)
            lit_px(118 + r % 5, (int32_t)(y + 1024.5f) - 1026 + r / 5, 1.0f, 0);
        if (hh == 240 && h0) {
            const char *s = ui.note[0] ? ui.note : !want_motor && !core.hand ? "PLAY: BACK ON THE ONE" : !ui.hinted ? "HOLD A BLACK KEY" : "";
            r = text_w(&FONT_XS, s);
            if (r)
                cv_rect(114 - r / 2, 103, r + 12, 17, C_BLACK);
            cv_text(120 - r / 2, 104, &FONT_XS, s, C_GRAY);
        }
        cv_blit(0, (uint32_t)(top + h0));
    }
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------------------ values --- */
#define Y_WHERE 17
#define Y_PIC 34
#define Y_LINE 134
#define Y_DIAL 180

/* the button that opened this, which of its pages it is, and what the same button opens next */
static void draw_head(void)
{
    static const char *const BTN[NB] = { "FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ", "PLAY", "REC", "OCT-", "OCT+" };
    char t[40], *b;
    int32_t x;
    int n = 1, at = page_at(ui.btn_at, ui.page, &n);
    const char *btn = BTN[ui.btn_at];
    cv_begin(240, Y_PIC, C_BLACK);
    cv_text(X0, 1, &FONT_B, PAGE[at].name, C_WHITE);
    if (ui.note[0])
        put_s(t, ui.note);
    else {
        b = put_s(put_n(t, beats(), 0), " BPM  ");
        put_s(b, core.cutting ? "CUTTING" : "ROUND AND ROUND");
    }
    cv_text(232 - text_w(&FONT_XS, t), 2, &FONT_XS, t, ui.note[0] ? C_WHITE : core.cutting ? C_GRAY : RED);
    x = text_w(&FONT_XS, btn) + 8;
    cv_rect(X0, Y_WHERE, x, 15, C_WHITE);
    cv_text(X0 + 4, Y_WHERE, &FONT_XS, btn, C_BLACK);
    if (n > 1) {
        put_n(put_s(put_n(t, ui.page + 1, 0), "/"), n, 0);
        cv_text(X0 + x + 6, Y_WHERE, &FONT_XS, t, C_WHITE);
        at = page_at(ui.btn_at, (ui.page + 1) % n, 0);
        b = put_s(t, "AGAIN: ");
        if (ui.btn_at == B_ENV)          /* its pages have one name: say what is on the next one */
            put_s(put_s(put_s(b, PAGE[at].k[0].label), ", "), PAGE[at].k[1].label);
        else
            put_s(b, PAGE[at].name);
        cv_text(232 - text_w(&FONT_XS, t), Y_WHERE, &FONT_XS, t, C_GRAY);
    } else if (ui.btn_at == B_ENV)
        cv_text(232 - text_w(&FONT_XS, "PRESET: OTHER SOUNDS"), Y_WHERE, &FONT_XS, "PRESET: OTHER SOUNDS", C_GRAY);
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
    int v = pl_voice_of(p);
    if (p >= S_DOWN && p <= S_PUSH)
        return 0;
    if (SK_PAR[p].need && want[SK_PAR[p].need - 1] == SK_PAR[p].need_not)
        return p == N_BEHIND ? "THE SECOND NEEDLE IS UP: TURN SECOND" : "NOTHING GOES INTO THE ROOM: TURN ECHO UP";
    if (v >= 0 && p != LEVELS[v] && want[LEVELS[v]] == 0)
        return "ITS LEVEL IS AT 0. SEE HOME";
    if (v >= PL_MURK && v <= PL_PING && p != LEVELS[v] && pl_level(&core, v, (float)core.score[core.ring]) <= 0.0f)
        return "ITS TIDE IS OUT JUST NOW. TIDE AT 0: IT STAYS";
    if (!want_motor)
        return "THE RECORD IS NOT TURNING: PLAY";
    return 0;
}

static void draw_line(void)
{
    char t[72], *b;
    const char *s;
    cv_begin(240, Y_DIAL - Y_LINE, C_BLACK);
    if (ui.turned >= 0) {
        b = put_s(put_name(t, ui.turned), "  ");
        put_value(b, ui.turned, want[ui.turned]);
        cv_text(X0, 1, &FONT_B, t, C_WHITE);
        s = quiet(ui.turned);
        wrap(X0, 17, 226, &FONT_XS, 14, s ? s : SK_PAR[ui.turned].say, s ? RED : C_HI);
    } else {
        cv_text(X0, 2, &FONT_XS, ui.btn_at == B_SEQ ? "WHITE KEYS CUT THE RING. ARP: AS IT WAS" : ui.btn_at == B_GLO ? "BLACK 1-6, HELD: A HAND ON THE RECORD" : core.cutting ?
                "SELECT: AN OLDER RING, ROUND AND ROUND" : "A DIAL CUTS THIS RING. REC: NEW BARS", C_HI);
        cv_text(X0, 19, &FONT_XS, "BLACK 7-11: FIVE RECORDS", C_GRAY);
    }
    cv_blit(0, Y_LINE);
}

/* a value's place on its dial, 0..135 */
static int place(int p, float v)
{
    float lo = (float)SK_PAR[p].lo, hi = (float)SK_PAR[p].hi, k = 0.0f;
    if (SK_PAR[p].unit[0] == 'H' || SK_PAR[p].unit[0] == 'm')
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

static void draw_dials(void)
{
    int k, i, r, page = page_at(ui.btn_at, ui.page, 0);
    char t[40];
    cv_begin(240, 240 - Y_DIAL, C_BLACK);
    for (k = 0; k < 4; k++) {
        const char *l = PAGE[page].k[k].label;
        int p = PAGE[page].k[k].p, hot = ui.turned == p && l, at;
        int32_t cx = 30 + 60 * k;
        if (!l)
            continue;
        at = place(p, (float)want[p]);
        cv_text(cx - text_w(&FONT_T, l) / 2, 0, &FONT_T, l, hot ? C_WHITE : C_GRAY);
        for (i = 0; i <= 135; i++) {
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, i <= at ? (hot ? C_WHITE : C_HI) : C_LINE);
            if (i == at)
                for (r = 6; r <= 21; r++)
                    dial_dot(cx, 28, i, r, 2, C_WHITE);
        }
        put_value(t, p, want[p]);
        cv_text(cx - text_w(&FONT_XS, t) / 2, 44, &FONT_XS, t, want[p] == pl_sound(ui.at, p) ? C_AMB : C_WHITE);   /* white: moved */
    }
    cv_blit(0, Y_DIAL);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.turned = ui.spun = -1;
    ui.btn_at = B_HOME;
    ui.bare = 1;                         /* the first thing is the picture */
    ui.redraw = 1;
}

void app_frame(void)
{
    static int32_t said;
    uint32_t now = plat_ms();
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
    if (want_hand)
        ui.hinted = 1;
    if (!ui.bare && now - ui.touched_at > 7000u) {   /* the hand is gone: the picture again */
        ui.bare = 1;
        ui.redraw = 1;
    }
    if (ui.bare) {
        if (ui.redraw || now - ui.drawn_at >= 33u)
            draw_picture(0, 240);
        ui.redraw = 0;
        return;
    }
    if (said != core.cutting) {
        said = core.cutting;
        ui.redraw = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw_head();
        draw_picture(Y_PIC, Y_LINE - Y_PIC);
        draw_line();
        draw_dials();
    } else if (now - ui.drawn_at >= 33u)
        draw_picture(Y_PIC, Y_LINE - Y_PIC);
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name as the audio side has it; step; drag (the record's speed, hundredths of the clock's); landed (how many
 * times it has come back); one (it is at one with the clock); ring (0: the newest); cutting; cuts (slices that are others); motor; bpm; bare; at (the
 * record, from 1); edited; reach (how many values have a dial); sound, clips, bad as every sketch */
int app_expect(const char *what, int *got)
{
    int p, i, k, n = 0;
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p];
            return 1;
        }
    if (!strcmp(what, "step"))
        *got = shown_step;
    else if (!strcmp(what, "drag"))
        *got = (int)(100.0f * core.drag + (core.drag < 0.0f ? -0.5f : 0.5f));
    else if (!strcmp(what, "landed"))
        *got = (int)core.landed;
    else if (!strcmp(what, "one"))
        *got = (core.at & PL_MASK) == (core.clock & PL_MASK) && core.at_f == core.clock_f;
    else if (!strcmp(what, "ring"))
        *got = pl_age(&core, core.ring);
    else if (!strcmp(what, "cutting"))
        *got = core.cutting;
    else if (!strcmp(what, "cuts")) {
        for (i = 0; i < 16; i++)
            n += core.cut[core.ring][i] != 0;
        *got = n;
    } else if (!strcmp(what, "motor"))
        *got = core.motor;
    else if (!strcmp(what, "bpm"))
        *got = (int)beats();
    else if (!strcmp(what, "bare"))
        *got = ui.bare;
    else if (!strcmp(what, "at"))
        *got = ui.at + 1;
    else if (!strcmp(what, "edited"))
        *got = ui.edited;
    else if (!strcmp(what, "sound"))
        *got = (int)out_sound;
    else if (!strcmp(what, "clips"))
        *got = (int)out_clips;
    else if (!strcmp(what, "bad"))
        *got = (int)out_bad;
    else if (!strcmp(what, "reach")) {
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
