/* SPDX-License-Identifier: MPL-2.0 */
/* NOCTURNAL ACCUMULATOR's app. The picture is lf1m's own (vis_accumulator in the piece this comes from): a layer that arrives in the
 * sound arrives in it, and moves with the level it is heard at. Under it the ten layers, a line of words, four dials.
 *   WHITE 1..10   a layer: here, or away. From then on it is the hand's; held down, it goes back to the tide
 *   WHITE 11..16  a night: a whole set of values. They start as the six in core.c; SAVE, then one of them, keeps this one there
 *   BLACK 1..3    while held: drown it, thin it, smear it into the echo.   The last: back to before the night was changed
 *   SELECT        picks a layer (SEL steps on);  ALGO: how many the tide brings;  PRESET: walks the six nights as they came
 *   HOME ENV LFO FX   one page each, for the picked layer: its first four values, its other four, what moves it, its echo
 *   SEQ           two pages: hits, loop, turn, accent, then run, split, slip. The picture there is every loop, each as long as it is
 *                 and with its own playhead, over the kick's bar; it stays when the hands are gone
 *   GLO           five pages, one after the other: speed, the tide, how it evolves, the echo, what is changed
 * What EVOLVE has done to a value is on its dial, the number in amber; a hand turning it goes on from there, and SAVE keeps it so.
 *   EDIT          the picked layer alone;  PLAY: the tide stands still, and again: it has every layer back
 * The head has the page buttons by name, the one that is open lit. A layer that is away comes in when one of its dials is turned.
 * After a while without a hand the picture has the whole screen.
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start. */
#define NP SK_DEEP
#define NSLOT 6                          /* nights kept, on white 11 .. 16 */
#define SET_MAGIC 0x31434F4Eu            /* "NOC1" */
#define IDLE_MS 12000u
#define HOLD_MS 600u

static sk_core core;                     /* the audio interrupt's alone (the screen reads single words of it) */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;
static float sk_buf[2u * APP_BLOCK];

static volatile int16_t want[NP];        /* the main loop's values */
static volatile int16_t applied[NP];     /* what the audio side last sent the core */
static volatile int32_t want_solo, want_hold;
static volatile uint8_t want_plain[NP], want_fresh;   /* a hand on a value, another night: what EVOLVE did is undone */
static volatile uint32_t want_seed;
static int32_t applied_solo, applied_hold;
static volatile int32_t shown_step = -1;
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;
static float gain_now;

static struct {
    uint32_t magic;
    int16_t at, spare;                   /* the night it starts on */
    int16_t base[NSLOT];                 /* which of the core's each was made from */
    int16_t slot[NSLOT][NP];
} set;
/* what earlier builds kept still loads: two of them had 13 values of the whole and no loops, one had all but the loops */
#define NG_1 13
#define NP_1 (NA_SEQ0 - NG + NG_1)
#define NP_2 NA_SEQ0

/* ------------------------------------------------------------------- pages --- */
enum { S_HOME, S_ENV, S_LFO, S_FX, S_SEQ, S_GLO, NSECT };
enum { GLO_SPEED, GLO_TIDE, GLO_EVOLVE, GLO_ECHO, GLO_CHANGED, NGLO };
static const uint8_t SECT_BTN[NSECT] = { B_HOME, B_ENV, B_LFO, B_FX, B_SEQ, B_GLO };
static const char *const SECT[NSECT] = { "HOME", "ENV", "LFO", "FX", "SEQ", "GLO" };
static const char *const GLO[NGLO] = { "SPEED", "THE TIDE", "EVOLVE", "THE ECHO", "CHANGED" };
static const char *const LAYER_OF[NL] = { "INSECTS", "KICK", "SUB", "HATS", "WALL", "REACH", "TABLA", "DEMBOW", "SOUL", "MELODY" };
static const char *const SHORT[NL] = { "INS", "KIK", "SUB", "HAT", "WAL", "REA", "TAB", "DEM", "SOU", "MEL" };
static const uint8_t GLO_P[NGLO - 1][4] = {
    { G_TEMPO, G_SWING, G_DARK, G_DUCK }, { G_CROWD, G_PACE, G_FADE, G_FAR }, { G_EVOLVE, G_CHAPTER, G_GUEST, 255 }, { G_ECHO, G_ETIME, G_EDAMP, G_EBLUR },
};
static const uint8_t RGB_OF[NL][3] = {   /* the script's palettes: insects, body, wall, reach, resolve */
    { 0, 220, 80 }, { 140, 80, 220 }, { 200, 100, 255 }, { 170, 190, 200 }, { 255, 40, 30 },
    { 80, 160, 255 }, { 255, 170, 60 }, { 255, 120, 60 }, { 255, 160, 200 }, { 150, 230, 255 },
};

enum { SCR_PAGE, SCR_SAVE };
#define NEV 16
static struct {
    int32_t layer, sect, glo, seq, list, scr;
    uint32_t btn, keys;
    int32_t held;                        /* the layer whose key is down, or -1 */
    uint32_t held_at, hand_at;           /* the last time anything was touched */
    int32_t turned;                      /* the value being turned, or -1 */
    uint32_t turned_at, note_at, spun_at, pic_at, low_at;
    int32_t spun, mid;
    uint32_t live;
    float speed, owed;
    int32_t at, base;                    /* the night we are on: 0..5 a key's, or -1; and which of the core's it was made from */
    int16_t was[NP];
    int32_t was_at, was_base;
    uint8_t edited, was_ok, was_edited, redraw, full, sown;
    char note[40];
    uint32_t seen[NL];                   /* the strikes, as the picture noticed them */
    struct { uint32_t s; int8_t note; float pan; } ev[NL][NEV];
    uint8_t ev_i[NL];
} ui;

static int hold_in(int p, int v) { return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v; }
static int layer_of(int p) { return na_layer(p); }
static int kind_of(int p) { return na_kind(p); }

/* the value on dial k of the page that is open, or -1 */
static int dial(int k)
{
    static const uint8_t V[S_SEQ][4] = { { V_LEVEL, V_A, V_B, V_C }, { V_D, V_E, V_F, V_G }, { V_AT, V_DEPTH, V_EVERY, V_SHAPE }, { V_SEND, 0, 0, 0 } };
    if (ui.sect == S_GLO)
        return ui.glo == GLO_CHANGED || GLO_P[ui.glo][k] == 255 ? -1 : GLO_P[ui.glo][k];
    if (ui.sect == S_SEQ) {
        static const uint8_t Q[2][4] = { { 0, Q_LOOP, Q_TURN, Q_ACCENT }, { Q_RUN, Q_SPLIT, Q_SLIP, 0 } };
        int l = ui.layer, q = Q[ui.seq][k];
        if (!na_loops(l))                /* these keep the bar */
            return k ? -1 : NA_P(l, l == L_KICK ? KIK_EVERY : l == L_SUB ? SUB_STEP : SOU_EVERY);
        return q ? NA_Q(l, q) : k ? -1 : l == L_HATS ? NA_P(l, HAT_PLAY) : l == L_DEMBOW ? NA_P(l, KIK_EVERY) : na_hits(l);
    }
    if (ui.sect == S_FX && k)
        return k == 1 ? G_ETIME : k == 2 ? G_ECHO : G_DARK;
    return NA_P(ui.layer, V[ui.sect][k]);
}

/* what p stands at, as it is heard: its dial, or where EVOLVE has it */
static int stands(int p)
{
    float v = want[p] == applied[p] && core.evo[p] != 0.0f ? na_heard(&core, p) : (float)want[p];
    return hold_in(p, (int)(v < 0.0f ? v - 0.5f : v + 0.5f));
}

static int set_load(void)
{
    int size = plat_store_size(OBJ_SETTINGS), n = NP - ((int)sizeof set - size) / (2 * NSLOT), k, p;
    int16_t *all = set.slot[0];
    if (size != (int)sizeof set - 2 * NSLOT * (NP - n) || (n != NP && n != NP_1 && n != NP_2) || plat_store_load(OBJ_SETTINGS, &set, sizeof set) != size || set.magic != SET_MAGIC)
        return 0;
    for (k = NSLOT - 1; k >= 0 && n != NP; k--)   /* spread out in place, from the end */
        for (p = NP - 1; p >= 0; p--) {
            int from = n == NP_2 || p < NG_1 ? p : p < NG ? NP : p - NG + NG_1;
            set.slot[k][p] = from < n && p < NA_SEQ0 ? all[k * n + from] : (int16_t)SK_PAR[p].def;
        }
    return 1;
}

void app_init(void)
{
    int k, p;
    if (!set_load()) {
        set.magic = SET_MAGIC;
        set.at = set.spare = 0;
        for (k = 0; k < NSLOT; k++) {
            set.base[k] = (int16_t)k;
            for (p = 0; p < NP; p++)
                set.slot[k][p] = (int16_t)na_night(k, p);
        }
    }
    if (set.at < 0 || set.at >= NSLOT)
        set.at = 0;
    for (k = 0; k < NSLOT; k++) {
        if (set.base[k] < 0 || set.base[k] >= NA_NIGHTS)
            set.base[k] = 0;
        for (p = 0; p < NP; p++)
            set.slot[k][p] = (int16_t)hold_in(p, set.slot[k][p]);
    }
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
    if (want_seed) {
        na_seed(&core, want_seed);
        want_seed = 0;
    }
    if (want_fresh) {
        want_fresh = 0;
        na_fresh(&core);
    }
    for (p = 0; p < NP; p++) {
        int16_t w = want[p];
        if (want_plain[p]) {
            want_plain[p] = 0;
            na_plain(&core, p);
        }
        if (w != applied[p]) {
            applied[p] = w;
            sk_deep(&core, p, w);
        }
    }
    if (want_solo != applied_solo)
        na_solo(&core, applied_solo = want_solo);
    if (want_hold != applied_hold)
        na_hold(&core, applied_hold = want_hold);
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

/* "wall.metal-tone": METAL TONE, or WALL METAL TONE when whole */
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

/* over a dial: nine letters at most */
static void put_label(char *b, int p)
{
    if (p == NA_P(L_WALL, WAL_MTONE))
        put_s(b, "MTL TONE");
    else if (p == NA_P(L_WALL, WAL_MLEN))
        put_s(b, "MTL LEN");
    else
        put_name(b, p, 0);
}

static char *put_bars(char *b, int s16)
{
    int one = s16 % 16 ? 4 : 16;
    if (s16 % 4)
        return put_s(put_n(b, s16, 0), "/16");
    return put_s(put_n(b, s16 / one, 0), one == 16 ? s16 == 16 ? " BAR" : " BARS" : s16 == 4 ? " BEAT" : " BEATS");
}

static char *put_value(char *b, int p, int v)
{
    static const char *const SHAPE[NA_SHAPES] = { "WANDER", "SINE", "TRI", "RAMP", "STEP", "RANDOM", "RISE", "FALL" };
    static const char *const IN[3] = { "AWAY", "TIDE", "HERE" };
    const char *u = SK_PAR[p].unit;
    int k = kind_of(p), l = layer_of(p);
    if (k == V_AT) {
        put_label(b, na_target(l, v));
        while (*b)
            b++;
        return b;
    }
    if (k == V_SHAPE)
        return put_s(b, SHAPE[v]);
    if (k == V_IN)
        return put_s(b, IN[v]);
    if (k == V_EVERY)
        return put_bars(b, v);
    if (p == G_NIGHT)
        return put_s(b, v ? "MOVES" : "STILL");
    if (p == NA_P(L_KICK, KIK_EVERY))
        return put_bars(b, 4 * v);
    b = put_n(b, v, SK_PAR[p].dec);
    if (l >= 0 && p == na_hits(l))       /* of so many steps */
        return put_n(put_s(b, " OF "), stands(NA_Q(l, Q_LOOP)), 0);
    if (*u && *u != '/')
        *b++ = ' ';
    b = put_s(b, u);
    if (v == 1 && u[0] == 'B' && u[1] == 'A')   /* 1 BAR */
        *--b = 0;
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
    put_s(put_s(ui.note, a), b);
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

/* ------------------------------------------------------------------- hands --- */
static void look_at(int l)
{
    ui.layer = l;
    if (ui.sect == S_GLO)
        ui.sect = S_HOME;
    ui.turned = -1;
    ui.redraw = 1;
    if (want_solo)                       /* alone stays alone, on the one now in hand */
        want_solo = l + 1;
}

static int comes(int l)                  /* here, or on its way */
{
    int in = want[NA_P(l, V_IN)];
    return in == IN_HERE || (in == IN_NIGHT && core.here_to[l] > 0.5f);
}

static void put_in(int l, int in)
{
    want[NA_P(l, V_IN)] = (int16_t)in;
    note(LAYER_OF[l], in == IN_HERE ? ": IN. YOURS NOW" : in == IN_AWAY ? ": OUT, UNTIL YOU SAY" : ": WITH THE TIDE AGAIN");
}

static void remember(void)
{
    int p;
    for (p = 0; p < NP; p++)
        ui.was[p] = want[p];
    ui.was_at = ui.at;
    ui.was_base = ui.base;
    ui.was_edited = ui.edited;
    ui.was_ok = 1;
}

static void recall(int k)                /* a kept night */
{
    int p;
    remember();
    want_fresh = 1;
    for (p = 0; p < NP; p++)
        want[p] = set.slot[k][p];
    ui.at = k;
    ui.base = set.base[k];
    ui.edited = 0;
    note("NIGHT: ", NA_NIGHT[ui.base]);
}

static void walk(int e)                  /* the six as they came, a detent each */
{
    int n = ui.base + (e > 0 ? 1 : -1), p;
    n = n < 0 ? 0 : n >= NA_NIGHTS ? NA_NIGHTS - 1 : n;
    if (n == ui.base && !ui.edited) {
        note("NIGHT: ", NA_NIGHT[n]);
        return;
    }
    remember();
    want_fresh = 1;
    for (p = 0; p < NP; p++)
        want[p] = (int16_t)na_night(n, p);
    ui.at = -1;
    ui.base = n;
    ui.edited = 0;
    note("NIGHT: ", NA_NIGHT[n]);
}

static void back(void)                   /* to before the night was changed; again: forth */
{
    int p, a = ui.at, b = ui.base, e = ui.edited;
    if (!ui.was_ok) {
        note("NOTHING TO GO BACK TO", "");
        return;
    }
    want_fresh = 1;
    for (p = 0; p < NP; p++) {
        int16_t v = want[p];
        want[p] = ui.was[p];
        ui.was[p] = v;
    }
    ui.at = ui.was_at, ui.base = ui.was_base, ui.edited = ui.was_edited;
    ui.was_at = a, ui.was_base = b, ui.was_edited = (uint8_t)e;
    note("BACK TO ", NA_NIGHT[ui.base]);
}

static void keep(int k)
{
    char t[4];
    int p;
    for (p = 0; p < NP; p++)
        set.slot[k][p] = (int16_t)stands(p);   /* as it is heard now */
    set.base[k] = (int16_t)ui.base;
    set.at = (int16_t)k;
    ui.at = k;
    ui.edited = 0;
    ui.scr = SCR_PAGE;
    put_n(t, 11 + k, 0);
    note(plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0 ? "KEPT ON WHITE KEY " : "COULD NOT KEEP IT ON KEY ", t);
}

static int changed(void)                 /* since the night as it came */
{
    int p, n = 0;
    for (p = 0; p < NP; p++)
        n += want[p] != na_night(ui.base, p);
    return n;
}
#define LIST 9                           /* lines of it on a screen */

static void button(int b)
{
    int k;
    for (k = 0; k < NSECT; k++)
        if (SECT_BTN[k] == b) {
            if (k == S_GLO && ui.sect == S_GLO && ui.scr == SCR_PAGE) {   /* the only button with more than one page */
                if (ui.glo == GLO_CHANGED && (ui.list + 1) * LIST < changed())
                    ui.list++;
                else {
                    ui.glo = (ui.glo + 1) % NGLO;
                    ui.list = 0;
                }
            } else if (k == S_GLO)
                ui.glo = GLO_SPEED;
            else if (k == S_SEQ)
                ui.seq = ui.sect == S_SEQ && ui.scr == SCR_PAGE && na_loops(ui.layer) && !ui.seq;
            ui.sect = k;
            ui.scr = SCR_PAGE;
            ui.turned = -1;
            ui.redraw = 1;
            app_say(k == S_GLO ? GLO[ui.glo] : LAYER_OF[ui.layer], k == S_GLO ? "" : SECT[k]);
            return;
        }
    if (b == B_SEL)
        look_at((ui.layer + 1) % NL);
    else if (b == B_EDIT) {
        want_solo = want_solo ? 0 : ui.layer + 1;
        note(want_solo ? LAYER_OF[ui.layer] : "ALL", want_solo ? " ALONE" : " OF THEM");
    } else if (b == B_PLAY) {
        want[G_NIGHT] = !want[G_NIGHT];
        if (want[G_NIGHT])
            for (k = 0; k < NL; k++)
                want[NA_P(k, V_IN)] = IN_NIGHT;
        note(want[G_NIGHT] ? "THE TIDE HAS THEM ALL AGAIN" : "THE TIDE STANDS STILL", "");
    } else if (b == B_SAVE) {
        ui.scr = ui.scr == SCR_SAVE ? SCR_PAGE : SCR_SAVE;
        ui.redraw = 1;
        app_say(ui.scr == SCR_SAVE ? "SAVE: PRESS WHITE KEY 11 TO 16" : "NOT KEPT", "");
    } else
        note("NOTHING ON THIS BUTTON", "");
}

/* e clicks as steps: a slow hand gets one for one, a fast one covers a value's whole range in some 36 (GNOMON's, from lf1m's hands) */
static int32_t quick(int p, int32_t e)
{
    uint32_t now = plat_ms(), dt = now - ui.spun_at;
    int32_t v, all = 0, n;
    float most, x;
    if (ui.spun != p || dt > 120u || (float)e * ui.speed < 0.0f)     /* another value, a rest, a turn back: from slow */
        ui.speed = ui.owed = 0.0f;
    else
        ui.speed += 0.5f * ((float)e * 1000.0f / (float)(dt < 8u ? 8u : dt) - ui.speed);
    ui.spun = p;
    ui.spun_at = now;
    for (v = SK_PAR[p].lo; v < SK_PAR[p].hi && all < 1000; all++)
        v = na_step(p, v, 1);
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

static void turn(int p, int32_t e)
{
    int v, at, l = p < 0 ? -1 : layer_of(p);
    char t[48], u[24];
    ui.scr = SCR_PAGE;
    if (p < 0) {
        if (ui.sect == S_SEQ && !na_loops(ui.layer))
            note(LAYER_OF[ui.layer], " KEEPS THE BAR. IT HAS NO LOOP");
        else
            note("NO DIAL HERE. ", ui.sect == S_SEQ ? "SEQ GOES ON" : "GLO GOES ON");
        return;
    }
    if (p == ui.spun && plat_ms() - ui.spun_at > 150u)
        ui.mid = 0;
    at = stands(p);
    v = na_step(p, at, quick(p, e));
    if (l >= 0 && want[NA_P(l, V_IN)] == IN_NIGHT && !comes(l))      /* a hand on it: it is wanted here */
        put_in(l, IN_HERE);
    if (p == ui.mid && !at)
        return;                          /* still the spin that stopped in the middle */
    ui.mid = 0;
    if (SK_PAR[p].lo < 0 && ((v < 0 && at > 0) || (v > 0 && at < 0)))
        v = 0, ui.mid = p;               /* a spin stops in the middle, until the hand rests */
    ui.turned = p;
    ui.turned_at = plat_ms();
    ui.redraw = 1;
    if (v == at)
        return;
    want_plain[p] = 1;                   /* (the audio side undoes first, then sets) */
    want[p] = (int16_t)v;
    ui.edited = 1;
    put_name(t, p, 1);
    put_value(u, p, v);
    app_say(t, u);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS, BLACK[11] = PLAT_BLACK_KEYS;
    uint32_t btn = plat_buttons(), keys = plat_keys(), hit = btn & ~ui.btn, down = keys & ~ui.keys, lit = 0, klit = 0, now = plat_ms();
    int32_t e, any = btn || keys, held = 0;
    int k;
    ui.btn = btn;
    ui.keys = keys;
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    if ((e = plat_enc(EN_SELECT)) != 0) {
        k = ui.layer + (e > 0 ? 1 : -1);
        look_at(k < 0 ? 0 : k >= NL ? NL - 1 : k);
        any = 1;
    }
    if ((e = plat_enc(EN_ALGO)) != 0)
        turn(G_CROWD, e), any = 1;
    if ((e = plat_enc(EN_PRESET)) != 0)
        walk(e), any = 1;
    for (k = 0; k < 4; k++)
        if ((e = plat_enc(EN_K1 + k)) != 0)
            turn(dial(k), e), any = 1;
    for (k = 0; k < 16; k++)
        if (down >> WHITE[k] & 1u) {
            if (k >= NL && ui.scr == SCR_SAVE)
                keep(k - NL);
            else if (k >= NL)
                recall(k - NL);
            else {
                ui.scr = SCR_PAGE;
                look_at(k);
                put_in(k, comes(k) ? IN_AWAY : IN_HERE);
                ui.held = k;
                ui.held_at = now;
            }
        }
    if (ui.held >= 0) {
        if (!(keys >> WHITE[ui.held] & 1u))
            ui.held = -1;
        else if (now - ui.held_at > HOLD_MS) {
            put_in(ui.held, IN_NIGHT);
            ui.held = -1;
        }
    }
    for (k = 0; k < 3; k++)
        held |= (int32_t)(keys >> BLACK[k] & 1u) << k;
    if (held != want_hold) {
        want_hold = held;
        ui.redraw = 1;
    }
    if (down >> BLACK[10] & 1u)
        back();
    for (k = 3; k < 10; k++)
        if (down >> BLACK[k] & 1u)
            note("NOTHING ON THIS KEY", "");
    if (any && !ui.sown) {               /* the first touch comes when it comes: no two evenings run the same course */
        ui.sown = 1;
        want_seed = now | 1u;
    }
    if (any)
        ui.hand_at = now;
    if (want[G_NIGHT])
        lit |= 1u << B_PLAY;
    lit |= 1u << (ui.scr == SCR_SAVE ? B_SAVE : SECT_BTN[ui.sect]);
    if (want_solo)
        lit |= 1u << B_EDIT;
    for (k = 0; k < NL; k++)
        if (ui.scr != SCR_SAVE && comes(k))
            klit |= 1u << WHITE[k];
    for (k = 0; k < NSLOT; k++)
        if (ui.scr == SCR_SAVE || k == ui.at)
            klit |= 1u << WHITE[NL + k];
    plat_glow(1);
    plat_leds(lit, klit);
}

void app_input_only(void) { input(); }

/* ------------------------------------------------------------------ screen --- */
#define V_X0 10
#define H_HEAD 18
#define H_PIC 108
#define Y_LOW (H_HEAD + H_PIC)           /* the ten, and the words */
#define Y_DIAL 180
#define C_OPEN RGB(255, 170, 60)

/* light on what is there already: the brighter of the two, a channel at a time. a: 0..256 */
typedef struct { uint16_t r, g, b; } ink;
static ink ink_of(int l, float a)
{
    ink i;
    uint32_t q = (uint32_t)(p_clamp(a, 0.0f, 1.0f) * 256.0f);
    i.r = (uint16_t)(RGB_OF[l][0] * q >> 11);
    i.g = (uint16_t)(RGB_OF[l][1] * q >> 10);
    i.b = (uint16_t)(RGB_OF[l][2] * q >> 11);
    return i;
}
static uint16_t solid(ink i) { return (uint16_t)(i.r << 11 | i.g << 5 | i.b); }

static void dot(int32_t x, int32_t y, ink i)
{
    uint16_t *q;
    uint32_t w, r, g, b;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    w = swap16(*q);
    r = w >> 11, g = w >> 5 & 63u, b = w & 31u;
    *q = swap16((uint16_t)((r > i.r ? r : i.r) << 11 | (g > i.g ? g : i.g) << 5 | (b > i.b ? b : i.b)));
}

static void circle(int32_t cx, int32_t cy, int32_t r, ink i)
{
    int32_t x = r, y = 0, e = 1 - r;
    if (r < 1)
        return;
    while (x >= y) {
        dot(cx + x, cy + y, i); dot(cx - x, cy + y, i); dot(cx + x, cy - y, i); dot(cx - x, cy - y, i);
        dot(cx + y, cy + x, i); dot(cx - y, cy + x, i); dot(cx + y, cy - x, i); dot(cx - y, cy - x, i);
        y++;
        if (e < 0)
            e += 2 * y + 1;
        else
            x--, e += 2 * (y - x) + 1;
    }
}

static void bar(int32_t x, int32_t y, int32_t w, int32_t h, ink i)
{
    int32_t a, b;
    for (b = 0; b < h; b++)
        for (a = 0; a < w; a++)
            dot(x + a, y + b, i);
}

static int32_t near(float x) { return (int32_t)(x + 1024.5f) - 1024; }   /* the nearest whole one, for anything on the screen */

/* what the picture is drawn from, read once a picture: it is drawn in two halves when it fills the screen */
static struct { float here[NL], lit[NL]; uint32_t t; float s16; } see;

static void look(void)
{
    /* each layer's level as it peaks at its defaults (measured): that is full light. Louder or softer shows */
    static const float FULL[NL] = { 0.90f, 0.92f, 0.38f, 0.33f, 0.28f, 0.18f, 0.37f, 0.76f, 0.12f, 0.13f };
    uint32_t n, ph, k;
    int l, guard = 4;
    do {                                 /* the clock is two words, and the interrupt moves both */
        n = *(volatile uint32_t *)&core.n32;
        ph = *(volatile uint32_t *)&core.ph;
    } while (n != *(volatile uint32_t *)&core.n32 && --guard);
    see.t = n << 20 | ph >> 12;          /* 4096 32nds to a turn: whole multiples of it are sines with no seam */
    see.s16 = (float)(n & 0x1FFFu) * 0.5f + (float)ph * (0.5f / 4294967296.0f);
    for (l = 0; l < NL; l++) {
        float x = core.env[l] / FULL[l], h = core.here[l];
        if (want_solo ? want_solo != l + 1 : ui.turned >= 0 && !ui.full && layer_of(ui.turned) >= 0 && layer_of(ui.turned) != l)
            h *= want_solo ? 0.12f : 0.3f;     /* the one in hand stands out */
        see.here[l] = h;
        see.lit[l] = p_sqrt(p_clamp(x, 0.0f, 1.0f));
        k = core.hits[l];
        if (k != ui.seen[l]) {
            ui.seen[l] = k;
            ui.ev_i[l] = (uint8_t)((ui.ev_i[l] + 1) % NEV);
            ui.ev[l][ui.ev_i[l]].s = core.s16;
            ui.ev[l][ui.ev_i[l]].note = core.note[l];
            ui.ev[l][ui.ev_i[l]].pan = core.pan[l];
        }
    }
}

static float turnf(uint32_t rate, float cycles) { return p_sin(see.t * rate + (uint32_t)(int32_t)(cycles * 1073741824.0f) * 4u); }   /* cycles: under 2 */

/* the piece, h rows of it from y. The shapes are vis_accumulator's; the tabla, hats, dembow and melody had none there */
static void scene(int32_t h)
{
    float H = (float)h, a, lit;
    int32_t cx = 120, cy = h / 2, i, k, x, y, was;
    int l;
    /* the wall: eight bands leaning in and out */
    if (see.here[L_WALL] > 0.0f)
        for (i = 0; i < 8; i++) {
            a = turnf(97u, 0.11f * (float)i);
            a = (a < 0.0f ? -a : a) * see.here[L_WALL] * (0.45f + 0.55f * see.lit[L_WALL]);
            if (a > 0.25f)
                bar(0, h * i / 8, 240, h * (i + 1) / 8 - h * i / 8, ink_of(L_WALL, 0.42f * a));
        }
    /* the soul: four slow circles */
    if (see.here[L_SOUL] > 0.0f)
        for (i = 0; i < 4; i++) {
            a = see.here[L_SOUL] * (0.62f - 0.12f * (float)i) * (0.35f + 0.65f * see.lit[L_SOUL]);
            k = near(H * (0.17f + 0.13f * (float)i) + turnf(12u, 0.16f * (float)i) * 0.035f * H);
            circle(cx, cy, k, ink_of(L_SOUL, a));
        }
    /* the reach: a long line for each of its notes */
    if (see.here[L_REACH] > 0.0f)
        for (i = 0; i < 5; i++) {
            if (core.rea_v[i] <= 0.0f)
                continue;
            a = see.here[L_REACH] * core.rea_v[i] * (0.18f + 0.5f * see.lit[L_REACH]) * (0.6f + 0.1f * (float)i);
            for (was = -1, x = 0; x < 240; x++) {
                y = near(H * (0.3f + 0.1f * (float)i) + turnf(20u + 4u * (uint32_t)i, (float)x * 0.0032f) * H * (0.06f + 0.02f * (float)i) * see.here[L_REACH]);
                for (k = was < 0 ? y : was; k != y; k += y > k ? 1 : -1)
                    dot(x, k, ink_of(L_REACH, a));
                dot(x, was = y, ink_of(L_REACH, a));
            }
        }
    /* the sub: a line that swings as far as it is loud, with a finer ripple the wider its filter is open */
    if (see.here[L_SUB] > 0.0f) {
        ink in = ink_of(L_SUB, see.here[L_SUB] * (0.25f + 0.6f * see.lit[L_SUB]));
        float open = na_place(NA_P(L_SUB, SUB_CUT), core.val[NA_P(L_SUB, SUB_CUT)]);
        lit = see.lit[L_SUB] * see.here[L_SUB] * H;
        for (was = -1, x = 8; x < 232; x++) {
            y = near(0.72f * H + lit * (0.07f * turnf(118u, (float)x * 0.0064f) + 0.035f * turnf(59u, (float)x * 0.016f)
                                        + 0.08f * open * open * turnf(301u, (float)x * 0.055f - (float)(int32_t)((float)x * 0.055f))));
            for (k = was < 0 ? y : was; k != y; k += y > k ? 1 : -1)
                dot(x, k, in);
            dot(x, y, in);
            dot(x, y + 1, in);
            was = y;
        }
    }
    /* the kick: a ring thrown out by the hit, falling back as it is heard to */
    if (see.lit[L_KICK] > 0.02f) {
        k = near(H * (0.06f + 0.34f * see.lit[L_KICK]));
        for (i = 0; i < 3; i++)
            circle(cx, cy, k - i, ink_of(L_KICK, see.here[L_KICK] * see.lit[L_KICK] * 1.2f));
    }
    /* the dembow: a square on its corner */
    if (see.lit[L_DEMBOW] > 0.02f) {
        k = near(H * (0.05f + 0.4f * see.lit[L_DEMBOW]));
        for (i = 0; i <= k; i++)
            for (l = 0; l < 2; l++) {
                ink in = ink_of(L_DEMBOW, see.here[L_DEMBOW] * see.lit[L_DEMBOW]);
                dot(cx + i, cy - k + i + l, in); dot(cx - i, cy - k + i + l, in);
                dot(cx + i, cy + k - i - l, in); dot(cx - i, cy + k - i - l, in);
            }
    }
    /* a guest: far off, high up */
    if (core.g_amp[0] > 0.01f && !want_solo) {
        a = p_clamp(core.g_amp[0] * 2.0f, 0.0f, 1.0f);
        x = near(120.0f + 150.0f * core.g_pan);
        k = near(H * (0.10f - 0.07f * a)) + 1;
        circle(x, near(0.17f * H), k, ink_of(L_HATS, 0.7f * a));
        circle(x, near(0.17f * H), 2 * k, ink_of(L_HATS, 0.3f * a));
    }
    /* the insects */
    for (i = 0; i < 15 && see.here[L_INSECTS] > 0.0f; i++) {
        a = see.here[L_INSECTS] * (0.35f + 0.2f * turnf(81u, 0.16f * (float)i));
        if ((core.hits[L_INSECTS] + 3u * (uint32_t)i) % 8u < 5u)
            a += see.here[L_INSECTS] * 0.7f * see.lit[L_INSECTS];
        x = near(120.0f + 112.0f * turnf(12u, 0.27f * (float)i - (float)(int32_t)(0.27f * (float)i)));
        y = near(0.5f * H + 0.44f * H * turnf(8u, 0.366f * (float)i - (float)(int32_t)(0.366f * (float)i)));
        bar(x, y, 2, 2, ink_of(L_INSECTS, a));
    }
    /* what is struck one at a time: where and when, fading as it gets older */
    for (l = 0; l < NL; l++) {
        if ((l != L_HATS && l != L_TABLA && l != L_MELODY) || see.here[l] <= 0.0f)
            continue;
        for (i = 0; i < NEV; i++) {
            float age = see.s16 - (float)(ui.ev[l][i].s & 0xFFFu);
            int nt = ui.ev[l][i].note;
            age += age < -2048.0f ? 4096.0f : 0.0f;
            if (!ui.seen[l] || age < -1.0f || age > 32.0f || (i > ui.ev_i[l] && ui.seen[l] < NEV))
                continue;
            age = age < 0.0f ? 0.0f : age;
            if (l == L_HATS) {           /* along the top, a place for each 16th; the open one hangs lower */
                a = see.here[l] * 0.8f * p_exp2(-0.45f * age);
                bar(3 + 15 * (int32_t)(ui.ev[l][i].s % 16u), 3, 2, nt ? h / 8 : h / 20, ink_of(l, a));
            } else if (l == L_TABLA) {   /* three skins, high to low */
                a = see.here[l] * p_exp2(-0.8f * age);
                x = near(120.0f + 90.0f * p_clamp(ui.ev[l][i].pan * 1.6f, -1.0f, 1.0f));
                y = near(H * (0.62f - 0.13f * (float)nt));
                k = near(H * 0.028f + 1.0f + 0.9f * age);
                circle(x, y, k, ink_of(l, a));
                if (age < 1.0f)
                    bar(x - 1, y - 1, 3, 3, ink_of(l, a));
            } else {                     /* the melody drifts off to the left */
                static const int8_t HIGH[7] = { 2, 3, 4, 6, 5, 1, 3 };
                a = see.here[l] * 0.9f * p_exp2(-0.16f * age);
                bar(near(206.0f - 6.5f * age), near(H * (0.62f - 0.07f * (float)HIGH[nt % 7])), 9, 2, ink_of(l, a));
            }
        }
    }
}

/* the picked layer's pattern, a cell a 16th (or a beat, where it is slower): what is struck, and where it is now */
static void draw_steps(int32_t y)
{
    int l = ui.layer, unit, n = na_cells(core.val, l, &unit), i, w = 220 / n, now;
    uint32_t lap;
    now = (int)na_where(core.val, l, core.s16, &lap);
    cv_rect(0, y - 3, 240, 11, C_BLACK);
    for (i = 0; i < n; i++) {
        int on = na_cell(core.val, l, (uint32_t)i, lap);
        cv_rect(V_X0 + i * w, y, w - 2, 5, on ? solid(ink_of(l, i == now ? 1.0f : on == 2 ? 0.75f : 0.5f)) : i == now ? C_GRAY : C_LINE);
        if (i == now)
            cv_rect(V_X0 + i * w, y + 6, w - 2, 1, C_WHITE);
    }
}

/* every loop, a cell a step and all cells as wide, so that a longer loop is longer: how they come round apart is what there is to see.
 * As high as it is loud (ACCENT); the white line under each is where it is now */
static void draw_loops(void)
{
    static const uint8_t ROW[1 + NQL] = { L_KICK, L_INSECTS, L_HATS, L_WALL, L_REACH, L_TABLA, L_DEMBOW, L_MELODY };
    int r, i, n, unit, w, most = 16;
    for (r = 0; r <= NQL; r++) {
        n = na_cells(core.val, ROW[r], &unit);
        most = n > most ? n : most;
    }
    w = 200 / most;
    for (r = 0; r <= NQL; r++) {
        int l = ROW[r], mine = l == ui.layer, now;
        int32_t y = 3 + 13 * r;
        uint32_t lap;
        float a = 0.16f + 0.5f * core.here[l];
        n = na_cells(core.val, l, &unit);
        now = l == L_KICK ? (int)(core.s16 % 16u) : (int)na_where(core.val, l, core.s16, &lap);
        cv_text(mine ? 8 : 6, y - 1, &FONT_T, SHORT[l], mine ? C_WHITE : solid(ink_of(l, comes(l) ? 0.9f : 0.4f)));
        if (mine)
            cv_rect(2, y, 3, 9, C_WHITE);
        for (i = 0; i < n; i++) {
            int32_t x = 34 + i * w, h;
            int on = l == L_KICK ? na_on(core.val, l, core.s16 - core.s16 % 16u + (uint32_t)i) : na_cell(core.val, l, (uint32_t)i, lap);
            h = on && l != L_KICK ? near(8.0f * na_loud(core.val, l, (uint32_t)i, lap)) : 8;
            if (on)
                cv_rect(x, y + 8 - h, w - 1, h, solid(ink_of(l, i == now ? 0.3f + 0.7f * core.here[l] : a)));
            else
                cv_rect(x, y + 6, w - 1, 2, C_LINE);
            if (i == now)
                cv_rect(x, y + 9, w - 1, 2, C_WHITE);
        }
    }
}

/* the page buttons, by the names on them; the open one lit, and with how many pages it has when that is not one */
static void draw_head(void)
{
    char t[12];
    int k;
    int32_t x = 230;
    cv_text(V_X0, 2, &FONT_B, ui.scr == SCR_SAVE ? "KEEP" : ui.sect == S_GLO ? GLO[ui.glo] : LAYER_OF[ui.layer],
            ui.sect == S_GLO || ui.scr == SCR_SAVE ? C_WHITE : solid(ink_of(ui.layer, 1.0f)));
    for (k = NSECT - 1; k >= 0; k--) {
        int on = k == ui.sect && ui.scr == SCR_PAGE;
        put_s(t, SECT[k]);
        if (k == S_GLO && on)
            put_n(put_s(put_n(put_s(put_s(t, SECT[k]), " "), ui.glo + 1, 0), "/"), NGLO, 0);
        if (k == S_SEQ && on && na_loops(ui.layer))
            put_s(put_n(put_s(put_s(t, SECT[k]), " "), ui.seq + 1, 0), "/2");
        x -= text_w(&FONT_T, t);
        if (on)
            cv_rect(x - 3, 1, text_w(&FONT_T, t) + 5, 14, C_GRAY);
        cv_text(x, 2, &FONT_T, t, on ? C_BLACK : C_GRAY);
        x -= 8;
    }
}

static void draw_list(void)
{
    int p, n = 0;
    char t[32];
    for (p = 0; p < NP; p++) {
        if (want[p] == na_night(ui.base, p))
            continue;
        if (n / LIST == ui.list) {
            int32_t y = H_HEAD + 12 * (n % LIST);
            put_name(t, p, 1);
            cv_text(V_X0, y, &FONT_XS, t, C_GRAY);
            put_value(t, p, want[p]);
            cv_text(230 - text_w(&FONT_XS, t), y, &FONT_XS, t, C_WHITE);
        }
        n++;
    }
    if (!n)
        cv_text(V_X0, H_HEAD + 40, &FONT_XS, "NOTHING. THIS NIGHT IS AS IT CAME", C_HI);
}

static void draw_keep(void)
{
    char t[8];
    int k;
    cv_text(V_X0, H_HEAD + 14, &FONT_XS, "WHITE KEYS 11 TO 16 KEEP A NIGHT", C_WHITE);
    for (k = 0; k < NSLOT; k++) {
        int32_t y = H_HEAD + 34 + 12 * k;
        put_n(t, 11 + k, 0);
        cv_text(V_X0, y, &FONT_XS, t, C_HI);
        cv_text(V_X0 + 24, y, &FONT_XS, NA_NIGHT[set.base[k]], k == ui.at ? C_WHITE : C_GRAY);
    }
}

static const char *verb(int l, int in)
{
    return l == L_HATS || l == L_INSECTS ? in ? " COME" : " DRIFT OUT" : in ? " COMES" : " DRIFTS OUT";
}

/* the layer the tide is taking away just now, or -1: said in so many words, or it is taken for something a hand did */
static int leaving(void)
{
    int l, last = -1;
    for (l = 0; l < NL; l++)
        if (want[NA_P(l, V_IN)] == IN_NIGHT && core.here_to[l] < 0.5f && core.here[l] > 0.01f && (last < 0 || core.since[l] >= core.since[last]))
            last = l;
    return last;
}

/* what the tide does: "TABLA DRIFTS OUT. IT WILL BE BACK", or "WALL COMES. IN 3 BARS: TABLA COMES" */
static int news(void) { return want[G_NIGHT] && core.news && core.bar - core.news_bar < 4u ? core.news : NEWS_NONE; }

static void put_tide(char *b)
{
    static const char *const NEWS[] = { "", "EVERY NOTE MOVES. THE ROOT IS ", "THE KICK COMES EVERY ", "IT GETS DARKER", "IT OPENS UP A LITTLE", "THE ECHO SWELLS",
        "THE ECHO DRIES UP", "FEWER LAYERS FOR A WHILE", "MORE LAYERS FOR A WHILE", "THE SUB CHANGES SHAPE", "SOMEONE KNOCKS ON A FAR PIPE", "SOMETHING DRIPS NEXT DOOR",
        "THE VISITOR LEAVES", "PIPS NEXT DOOR, A FEW IN A ROW", "" };
    static const char *const NOTE[12] = { "F", "G FLAT", "G", "A FLAT", "A", "B FLAT", "B", "C", "D FLAT", "D", "E FLAT", "E" };
    int l, n = core.next_l;
    uint32_t in = core.next_bar - core.bar;
    if (news()) {
        b = put_s(b, NEWS[news()]);
        if (news() == NEWS_LOOP)         /* "TABLA STARTS OVER EVERY 13 STEPS NOW" */
            put_s(put_n(put_s(put_s(b, LAYER_OF[core.news_l]), core.news_l == L_HATS || core.news_l == L_INSECTS ? " START OVER EVERY " : " STARTS OVER EVERY "),
                        stands(NA_Q(core.news_l, Q_LOOP)), 0), " STEPS");
        if (news() == NEWS_ROOT)
            put_s(b, NOTE[((int)(core.root + 24.5f)) % 12]);
        if (news() == NEWS_KICK)
            put_bars(b, 4 * (int)(core.val[NA_P(L_KICK, KIK_EVERY)] + 0.5f));
        return;
    }
    if (!want[G_NIGHT]) {
        put_s(b, "THE TIDE STANDS STILL. PLAY: IT MOVES");
        return;
    }
    *b = 0;
    if ((l = leaving()) >= 0) {
        put_s(put_s(put_s(b, LAYER_OF[l]), verb(l, 0)), l == L_HATS || l == L_INSECTS ? ". THEY COME BACK" : ". IT COMES BACK");
        return;
    }
    for (l = 0; l < NL; l++) {
        if (core.here_to[l] - core.here[l] > 0.01f) {
            b = put_s(put_s(b, LAYER_OF[l]), verb(l, 1));
            b = put_s(b, ". ");
            break;
        }
    }
    if (n < 0 || n >= NL || in > 64u)
        return;
    b = put_bars(put_s(b, "IN "), 16 * (int)(in ? in : 1u));
    if (want[NA_P(n, V_IN)] != IN_NIGHT || comes(n) == core.next_in)
        put_s(b, ": THE NEXT ONE");      /* a hand was there first: the tide picks another when it gets there */
    else
        put_s(put_s(put_s(b, ": "), LAYER_OF[n]), verb(n, core.next_in));
}

/* whether p can be heard where the others stand: 0 it can, else 1 and what is in its way */
static int quiet(int p, int *by)
{
    int q = p, deep, l = layer_of(p), k = kind_of(p);
    for (deep = 0; SK_PAR[q].need && deep < 4; deep++) {
        *by = SK_PAR[q].need - 1;
        if (want[*by] == SK_PAR[q].need_not)
            return 1;
        q = *by;
    }
    if (l >= 0 && k > V_SEND && want[*by = NA_P(l, V_LEVEL)] == 0)
        return 1;
    if ((p == G_ETIME || p == G_EDAMP || p == G_EBLUR || k == V_SEND) && want[*by = G_ECHO] == 0)
        return 1;
    if (p == NA_P(L_INSECTS, INS_DHITS) && want[*by = NA_P(L_INSECTS, INS_DUST)] == 0)
        return 1;
    if ((p == NA_P(L_WALL, WAL_MTONE) || p == NA_P(L_WALL, WAL_MLEN)) && want[*by = NA_P(L_WALL, WAL_METAL)] == 0)
        return 1;
    if (p == NA_P(L_SUB, SUB_GLIDE) && want[*by = NA_P(L_SUB, SUB_STEP)] == 0)
        return 1;
    return 0;
}

/* s in lines no wider than w */
static void wrap(int32_t x, int32_t y, int32_t w, const felucca_font_t *f, int32_t h, const char *s, uint16_t c)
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
}

static void draw_low(void)
{
    char t[80], *b;
    const char *s;
    int l, q = 0, how;
    cv_begin(240, Y_DIAL - Y_LOW, C_BLACK);
    for (l = 0; l < NL; l++) {           /* the ten, as they stand: how much of it is here, and whose it is */
        int32_t x = 24 * l + 2, w = near(20.0f * core.here[l]);
        int mine = want[NA_P(l, V_IN)] != IN_NIGHT, moving = core.here_to[l] != core.here[l];
        int out = !mine && core.here_to[l] < 0.5f && core.here[l] > 0.01f;   /* the tide is taking it: its name blinks amber */
        ink in = ink_of(l, comes(l) ? 1.0f : 0.45f);
        cv_text(x + (20 - text_w(&FONT_T, SHORT[l])) / 2, 1, &FONT_T, SHORT[l], out ? (plat_ms() / 500u & 1u ? C_OPEN : C_GRAY) : comes(l) || core.here[l] > 0.0f ? solid(in) : C_GRAY);
        cv_rect(x, 13, 20, 3, C_LINE);
        cv_rect(x, 13, w, 3, solid(in));
        if (moving && (plat_ms() / 250u & 1u))
            cv_rect(x + (w > 18 ? 18 : w), 13, 2, 3, C_WHITE);
        if (mine)                        /* a hand's */
            cv_rect(x, 17, 20, 1, C_WHITE);
        if (l == ui.layer && ui.sect != S_GLO)
            cv_rect(x + 8, 19, 4, 2, C_WHITE);
    }
    if (ui.turned >= 0 && ui.scr == SCR_PAGE) {
        l = layer_of(ui.turned);
        b = put_s(put_name(t, ui.turned, 1), "  ");
        put_value(b, ui.turned, want[ui.turned]);
        cv_text(V_X0, 22, &FONT_XS, t, C_WHITE);
        how = quiet(ui.turned, &q);
        if (want_solo && l >= 0 && want_solo != l + 1)
            put_s(put_s(put_s(t, "YOU HEAR "), LAYER_OF[want_solo - 1]), " ALONE. EDIT: ALL"), how = 1;
        else if (how && kind_of(q) == V_IN)
            put_s(put_s(t, LAYER_OF[layer_of(q)]), " IS AWAY. ITS KEY BRINGS IT"), how = 1;
        else if (how)
            put_n(put_s(put_name(put_s(t, "SILENT NOW: "), q, 1), " IS AT "), want[q], 0);
        wrap(V_X0, 36, 226, &FONT_T, 10, how ? t : SK_PAR[ui.turned].say, how ? C_OPEN : C_HI);
    } else {
        if (want_hold)
            s = want_hold & NA_DROWN ? "DROWNED WHILE YOU HOLD IT" : want_hold & NA_THIN ? "THINNED WHILE YOU HOLD IT" : "SMEARED WHILE YOU HOLD IT";
        else if (ui.note[0])
            s = ui.note;
        else
            put_tide(t), s = t;
        cv_text(V_X0, 23, &FONT_XS, s, want_hold || ui.note[0] ? C_WHITE : C_HI);
        b = t;
        if (ui.scr == SCR_SAVE)
            put_s(t, "SAVE AGAIN: DON'T");
        else if (ui.sect == S_GLO) {     /* what the button gives next */
            if (ui.glo == GLO_CHANGED && (ui.list + 1) * LIST < changed())
                put_s(t, "GLO AGAIN: MORE OF THE LIST");
            else
                put_s(put_s(t, "GLO AGAIN: "), GLO[(ui.glo + 1) % NGLO]);
        } else if (want_solo)
            put_s(put_s(t, LAYER_OF[want_solo - 1]), " ALONE. EDIT: ALL OF THEM");
        else if (ui.sect == S_SEQ && !na_loops(ui.layer))
            put_s(put_s(t, LAYER_OF[ui.layer]), " KEEPS THE BAR. THE LOOPS SLIDE PAST");
        else if (ui.sect == S_SEQ)
            put_s(t, ui.seq ? "SEQ AGAIN: HITS, LOOP, TURN, ACCENT" : "SEQ AGAIN: RUN, SPLIT, SLIP");
        else if (news())
            put_s(t, news() == NEWS_LOOP ? "IT EVOLVES BY ITSELF. SEQ SHOWS THE LOOPS" : "IT EVOLVES BY ITSELF. GLO 3: HOW MUCH");
        else if (want[G_NIGHT] && leaving() >= 0)
            put_s(put_n(put_s(t, "THE TIDE DID THAT, NOT YOU. KEY "), leaving() + 1, 0), " KEEPS IT");
        else if (want[NA_P(ui.layer, V_IN)] != IN_NIGHT)
            put_s(put_s(t, LAYER_OF[ui.layer]), " IS YOURS. HOLD ITS KEY: THE TIDE'S");
        else
            put_s(t, "WHITE KEYS 1-10: A LAYER IN OR OUT");
        cv_text(V_X0, 38, &FONT_T, t, C_GRAY);
    }
    cv_blit(0, Y_LOW);
    ui.low_at = plat_ms();
}

/* a dot on a dial of radius r half pixels, at i of 0..135 */
static void dial_dot(int32_t cx, int32_t cy, int i, int r, int32_t w, uint16_t c)
{
    uint32_t ph = (uint32_t)(225 + 2 * i) * 11930465u;   /* a degree of a 32-bit turn, from the top */
    cv_rect(cx + near(p_sin(ph) * 0.5f * (float)r) - w / 2, cy - near(p_sin(ph + 0x40000000u) * 0.5f * (float)r) - w / 2, w, w, c);
}

static int moves(int p)                  /* its layer's movement is pushing p */
{
    int l = layer_of(p);
    return l >= 0 && want[NA_P(l, V_DEPTH)] && na_target(l, want[NA_P(l, V_AT)]) == p;
}

static int at_of(int p, float v) { return (int)(135.0f * na_place(p, v) + 0.5f); }

static void draw_dials(void)
{
    char t[24];
    int k, i, r;
    cv_begin(240, 240 - Y_DIAL, C_BLACK);
    for (k = 0; k < 4 && ui.scr == SCR_PAGE; k++) {
        int p = dial(k), hot = p == ui.turned, at;
        int32_t cx = 30 + 60 * k;
        if (p < 0)
            continue;
        at = at_of(p, (float)stands(p));
        put_label(t, p);
        cv_text(cx - text_w(&FONT_T, t) / 2, 0, &FONT_T, t, hot ? C_WHITE : C_GRAY);
        for (i = 0; i <= 135; i++)
            for (r = 20; r <= 26; r++)
                dial_dot(cx, 28, i, r, 1, i <= at && (at || !i) ? hot ? C_WHITE : C_HI : C_LINE);
        for (r = 6; r <= 21; r++)
            dial_dot(cx, 28, at, r, 2, C_WHITE);
        if (moves(p)) {                  /* the amber ring: how far it is pushed; the dot: where it is now */
            int l = layer_of(p), d = 135 * want[NA_P(l, V_DEPTH)] / 100, one = want[NA_P(l, V_SHAPE)] >= SH_RISE;
            int a = one ? d < 0 ? at + d : at : at - (d < 0 ? -d : d), b = one ? d < 0 ? at : at + d : at + (d < 0 ? -d : d);
            for (i = a < 0 ? 0 : a; i <= (b > 135 ? 135 : b); i++)
                dial_dot(cx, 28, i, 31, 1, C_OPEN);
            dial_dot(cx, 28, at_of(p, core.val[p]), 25, 5, C_OPEN);
        }
        if (stands(p) != want[p])        /* where the hand left it */
            dial_dot(cx, 28, at_of(p, (float)want[p]), 31, 3, C_GRAY);
        put_value(t, p, stands(p));
        cv_text(cx - text_w(&FONT_XS, t) / 2, 44, &FONT_XS, t, stands(p) != want[p] ? C_OPEN : want[p] == na_night(ui.base, p) ? C_HI : C_WHITE);   /* white: changed */
    }
    cv_blit(0, Y_DIAL);
}

/* the dark behind it all has a tint of its own for each root */
static uint16_t room(void)
{
    int r = (int)(core.root + (core.root < 0.0f ? -0.5f : 0.5f));
    return r == 0 ? C_BLACK : r == -2 ? RGB(0, 8, 24) : r == 3 ? RGB(0, 16, 16) : r == -4 ? RGB(16, 0, 24) : r == 5 ? RGB(16, 12, 0) : RGB(20, 0, 10);
}

static void draw_top(void)
{
    cv_begin(240, H_HEAD + H_PIC, ui.scr == SCR_SAVE || (ui.sect == S_GLO && ui.glo == GLO_CHANGED) ? C_BLACK : room());
    if (ui.scr == SCR_SAVE)
        draw_keep();
    else if (ui.sect == S_GLO && ui.glo == GLO_CHANGED)
        draw_list();
    else {
        cv_band(H_HEAD, H_PIC);
        if (ui.sect == S_SEQ)
            draw_loops();
        else {
            scene(H_PIC - 10);
            if (ui.sect != S_GLO)
                draw_steps(H_PIC - 8);
        }
        cv_band(0, H_HEAD + H_PIC);
    }
    draw_head();
    cv_blit(0, 0);
}

static void draw_full(void)              /* nobody's hands on it: the picture alone, in two halves */
{
    char t[64];
    int k;
    for (k = 0; k < 2; k++) {
        cv_begin(240, 120, room());
        cv_oy = -120 * k;
        scene(240);
        if (k) {
            put_tide(t);
            cv_text(120 - text_w(&FONT_T, t) / 2, 226, &FONT_T, t, C_GRAY);
        }
        cv_oy = 0;
        cv_blit(0, 120u * (uint32_t)k);
    }
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.turned = ui.spun = ui.held = -1;
    ui.layer = L_KICK;
    ui.at = set.at;
    ui.base = set.base[set.at];
    ui.hand_at = plat_ms();
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now;
    int k, full;
    uint32_t sum = 0;
    input();
    now = plat_ms();
    ann_tick(now);
    if (ui.turned >= 0 && now - ui.turned_at > 1800u) {   /* let go: the page again */
        ui.turned = -1;
        ui.redraw = 1;
    }
    if (ui.note[0] && now - ui.note_at > 2500u) {
        ui.note[0] = 0;
        ui.redraw = 1;
    }
    full = now - ui.hand_at > IDLE_MS && ui.scr == SCR_PAGE && ui.sect != S_SEQ && !(ui.sect == S_GLO && ui.glo == GLO_CHANGED);
    if (full != ui.full) {
        ui.full = (uint8_t)full;
        ui.redraw = 1;
    }
    if (!ui.redraw && now - ui.pic_at < (full ? 50u : 33u))
        return;
    ui.pic_at = now;
    look();
    if (full) {
        ui.redraw = 0;
        draw_full();
        return;
    }
    draw_top();
    for (k = 0; k < 4; k++)
        if (dial(k) >= 0)
            sum = sum * 137u + (uint32_t)( (moves(dial(k)) ? at_of(dial(k), core.val[dial(k)]) : 0) + 3 * stands(dial(k)) + 1);
    if (ui.redraw || sum != ui.live) {
        ui.live = sum;
        draw_dials();
    }
    if (ui.redraw || now - ui.low_at >= 125u)
        draw_low();
    ui.redraw = 0;
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name (tempo, kick.start) as the audio side has it; sound, clips, bad, step as every
 * sketch; solo; hold; at (the night's key, 11..16, or 10); base; edited; changed; here (how many are here or coming); full (the
 * picture has the screen); here.kick (hundredths); quiet; reach (how many values have a dial, a key or a button) */
int app_expect(const char *what, int *got)
{
    int p, l;
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p];
            return 1;
        }
    if (!strncmp(what, "here.", 5))
        for (l = 0; l < NL; l++)
            if (!strncmp(SK_PAR[NA_P(l, V_IN)].name, what + 5, strlen(what + 5))) {
                *got = (int)(100.0f * core.here[l] + 0.5f);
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
    else if (!strcmp(what, "hold"))
        *got = applied_hold;
    else if (!strcmp(what, "at"))
        *got = 11 + ui.at;
    else if (!strcmp(what, "base"))
        *got = ui.base;
    else if (!strcmp(what, "edited"))
        *got = ui.edited;
    else if (!strcmp(what, "changed"))
        *got = changed();
    else if (!strcmp(what, "layer"))
        *got = ui.layer + 1;
    else if (!strcmp(what, "full"))
        *got = ui.full;
    else if (!strcmp(what, "root"))
        *got = (int)core.root;
    else if (!strcmp(what, "chapters"))
        *got = (int)core.chaps;
    else if (!strcmp(what, "strayed")) {
        for (*got = 0, p = 0; p < NP; p++)
            *got += core.evo[p] != 0.0f;
    }
    else if (!strcmp(what, "here")) {
        for (*got = 0, l = 0; l < NL; l++)
            *got += core.here_to[l] > 0.5f;
    } else if (!strcmp(what, "reach")) {
        int was[4] = { ui.layer, ui.sect, ui.glo, ui.seq }, n = 0, k;
        static uint8_t has[NP];
        has[G_NIGHT] = 1;
        for (ui.layer = 0; ui.layer < NL; ui.layer++) {
            has[NA_P(ui.layer, V_IN)] = 1;
            for (ui.sect = 0; ui.sect < NSECT; ui.sect++)
                for (ui.glo = 0; ui.glo < NGLO; ui.glo++) {
                    ui.seq = ui.glo & 1;
                    for (k = 0; k < 4; k++)
                        if (dial(k) >= 0)
                            has[dial(k)] = 1;
                }
        }
        ui.layer = was[0], ui.sect = was[1], ui.glo = was[2], ui.seq = was[3];
        for (p = 0; p < NP; p++)
            n += has[p];
        *got = n;
    } else if (!strcmp(what, "quiet"))
        *got = ui.turned >= 0 ? quiet(ui.turned, &p) : 0;
    else
        return 0;
    return 1;
}
#endif
