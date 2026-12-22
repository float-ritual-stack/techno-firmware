/* SPDX-License-Identifier: MPL-2.0 */
/* GNOMON's app: four knobs in front, and behind them every value the sound is made of, in its own unit.
 *   HOME          the four knobs: TEMPO, RUMBLE, MURK, KICK TO MURK
 *   FX SEL ENV LFO   the values of the KICK, the RUMBLE, the MURK and how it OPENS, four to a page: again for its next page.
 *                 SELECT walks all the pages
 *   K1..K4        what the page shows. While one turns, the screen is that value and a sentence on what it does
 *   EDIT          hear this page's voice alone; again for all of them
 *   GLO           what is not at its default, to read a sound off the screen; again for more of it
 *   SAVE          then a white key: this sound is kept there. A white key by itself brings its sound back; the first black
 *                 key goes back to what was being turned before that, and forth again. Keys 1..5 start as the five takes
 * Two contexts, as in sketches/common/sk_app.c: app_frame writes wants, app_render applies them at its block's start. */
#define NP SK_DEEP
#define NSLOT 16
#define FAINT 20                         /* at or under this, MURK and RUMBLE are buried under the kick (measured, not heard) */
#define SET_MAGIC 0x314E4E47u            /* "GNN1": the values' order in SK_PAR is what is saved: a new one, a new magic */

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

static struct {
    uint32_t magic;
    uint16_t used;                       /* bit k: white key k holds a sound */
    int16_t at;                          /* the sound it starts on */
    int16_t slot[NSLOT][NP];
} set;

/* ------------------------------------------------------------------- pages --- */
typedef struct { const char *name; uint8_t first, pages, btn, solo; } voice_t;
static const voice_t VOICE[] = {
    { "GNOMON", GN_TEMPO, 1, B_HOME, 0 }, { "KICK", K_START, 3, B_FX, 1 },  { "RUMBLE", R_LEVEL, 2, B_SEL, 2 },
    { "MURK", M_ATTACK, 4, B_ENV, 3 },    { "OPENING", L_DEPTH, 1, B_LFO, 3 },
};
#define NVOICE 5
enum { SCR_PAGE, SCR_CHANGED, SCR_SAVE };

static struct {
    int32_t step, voice, page, scr, list;
    int32_t turned;                      /* the value being turned, or -1 */
    uint32_t turned_at, note_at, btn, keys;
    int32_t at, sure;                    /* the sound we are on, or -1; the key asked twice before it is replaced */
    int16_t was[NP];                     /* what was being turned before a sound was brought back */
    int32_t was_at;
    uint8_t edited, was_ok, was_edited, redraw, redraw_steps;
    char note[32];                       /* a word at the top, for two seconds */
} ui;

static int hold_in(int p, int v) { return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v; }

void app_init(void)
{
    int k, p;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != SET_MAGIC || set.at < 0 ||
        set.at >= NSLOT) {
        set.magic = SET_MAGIC;
        set.used = (1u << GN_TAKES) - 1u;
        set.at = 1;                      /* take 2 */
        for (k = 0; k < NSLOT; k++)
            for (p = 0; p < NP; p++)
                set.slot[k][p] = (int16_t)(k < GN_TAKES ? gn_take(k, p) : SK_PAR[p].def);
    }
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

static char *put_value(char *b, int p, int v, int capitals)
{
    const char *u = SK_PAR[p].unit;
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
static void go(int voice, int page)
{
    ui.voice = voice;
    ui.page = page;
    ui.scr = SCR_PAGE;
    ui.turned = -1;
    ui.redraw = 1;
    if (want_solo)                       /* alone stays alone, on the voice now in hand; the front page hears them all */
        want_solo = VOICE[voice].solo;
    app_say(VOICE[voice].name, "");
}

static void walk(int e)                  /* SELECT: every page in a row */
{
    int v = ui.voice, g = ui.page;
    for (; e > 0; e--)
        if (++g >= VOICE[v].pages) {
            v = (v + 1) % NVOICE;
            g = 0;
        }
    for (; e < 0; e++)
        if (--g < 0) {
            v = (v + NVOICE - 1) % NVOICE;
            g = VOICE[v].pages - 1;
        }
    go(v, g);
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

static void button(int b)
{
    int v;
    for (v = 0; v < NVOICE; v++)
        if (VOICE[v].btn == b)
            go(v, ui.scr == SCR_PAGE && ui.voice == v ? (ui.page + 1) % VOICE[v].pages : 0);
    if (b == B_EDIT) {
        want_solo = want_solo ? 0 : VOICE[ui.voice].solo;
        if (!VOICE[ui.voice].solo)
            note("PICK A VOICE FIRST", 0);
        else
            app_say(want_solo ? "ALONE" : "ALL", "");
    } else if (b == B_GLO) {
        ui.list = ui.scr == SCR_CHANGED && (ui.list + 1) * LIST < changed() ? ui.list + 1 : 0;
        ui.scr = SCR_CHANGED;
        app_say("WHAT IS CHANGED", "");
    } else if (b == B_SAVE) {
        ui.scr = ui.scr == SCR_SAVE ? SCR_PAGE : SCR_SAVE;
        ui.sure = -1;
        app_say(ui.scr == SCR_SAVE ? "SAVE: PRESS A WHITE KEY" : "NOT SAVED", "");
    }
    ui.redraw = 1;
}

static void turn(int k, int32_t e)
{
    int p = VOICE[ui.voice].first + 4 * ui.page + k, v = gn_step(p, want[p], e);
    char t[48];
    if (ui.scr != SCR_PAGE) {            /* the knobs belong to the page under a list: show it */
        ui.scr = SCR_PAGE;
        ui.redraw = 1;
    }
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
    (void)plat_enc(EN_ALGO);             /* these two do nothing here */
    (void)plat_enc(EN_PRESET);
    for (k = 0; k < NB; k++)
        if (hit >> k & 1u)
            button(k);
    if ((e = plat_enc(EN_SELECT)) != 0)
        walk(e);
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
    if (shown_step >= 0 && shown_step % 4 == 0)
        lit |= 1u << B_PLAY;             /* on the beat */
    lit |= ui.scr == SCR_PAGE ? 1u << VOICE[ui.voice].btn : ui.scr == SCR_SAVE ? 1u << B_SAVE : 1u << B_GLO;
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

static void draw_head(void)
{
    const voice_t *v = &VOICE[ui.voice];
    char t[32], *b;
    cv_begin(240, 40, C_BLACK);
    b = put_s(t, ui.scr == SCR_SAVE ? "SAVE" : ui.scr == SCR_CHANGED ? "CHANGED" : v->name);
    if (ui.scr != SCR_SAVE) {            /* "KICK 1/3" */
        int n = ui.scr == SCR_CHANGED ? (changed() + LIST - 1) / LIST : v->pages, at = ui.scr == SCR_CHANGED ? ui.list : ui.page;
        if (n > 1)
            put_n(put_s(put_n(put_s(b, " "), at + 1, 0), "/"), n, 0);
    }
    cv_text(10, 10, &FONT_B, t, C_WHITE);
    if (ui.note[0])
        put_s(t, ui.note);
    else if (want_solo && ui.scr == SCR_PAGE)
        put_s(t, "ALONE");
    else {
        b = put_n(put_s(t, "SOUND "), ui.at + 1, 0);
        if (ui.edited)
            put_s(b, " +");              /* turned since */
    }
    cv_text(230 - text_w(&FONT_XS, t), 12, &FONT_XS, t, ui.note[0] || want_solo ? C_WHITE : C_GRAY);
    cv_blit(0, 0);
}

static void bar(int32_t y, int32_t h, int p, uint16_t c)
{
    const sk_par *q = &SK_PAR[p];
    int32_t i, n = 0, all = 0, v;
    for (v = q->lo, i = 0; v < q->hi && i < 1000; i++) {   /* as many detents as the hand would turn */
        if (v < want[p])
            n++;
        v = gn_step(p, v, 1);
        all++;
    }
    cv_rect(10, y, 220, h, C_LINE);
    if (n)
        cv_rect(10, y, 220 * n / all, h, c);
}

/* whether turning p can be heard as things stand: 0 yes, 1 no, 2 hardly; q: the value that is in its way */
static int quiet(int p, int *q)
{
    int notes = p >= M_ATTACK && p <= M_DRIVE && p != M_LEVEL, edge = p >= M_CEIL && p <= M_DETUNE;
    int opening = p == GN_LINK || (p >= L_DEPTH && p <= L_SWAY), drone = want[M_BED] > 0;
    if (SK_PAR[p].need && want[*q = SK_PAR[p].need - 1] == SK_PAR[p].need_not)
        return 1;
    if (((p >= K_START && p <= K_CLATE) || p == GN_RUMBLE || (p >= R_LEVEL && p <= R_LATE)) && p != K_LEVEL &&
        want[*q = K_LEVEL] == 0)         /* (the rumble is the kick: none of one, none of the other) */
        return 1;
    if ((p == GN_RUMBLE || (p > R_LEVEL && p <= R_LATE)) && want[*q = R_LEVEL] == 0)
        return 1;
    if ((notes || edge) && want[*q = M_LEVEL] == 0)
        return 1;
    if ((p == GN_MURK || p == M_DUCK || p == M_TUNE || opening) && want[*q = M_LEVEL] == 0 && !drone)
        return 1;
    if (opening && want[*q = M_OPENS] == 0 && !(drone && want[M_BOPENS] > 0))
        return 1;
    if (((p >= M_ATTACK && p <= M_TUNE) || opening) && want[*q = GN_MURK] <= FAINT)
        return 2;
    if (p >= R_LEVEL && p <= R_LATE && want[*q = GN_RUMBLE] <= FAINT)
        return 2;
    return 0;
}

/* the value in hand, alone and large */
static void draw_turned(void)
{
    int p = ui.turned, q = -1, how = quiet(p, &q);
    char t[48], *b;
    put_name(t, p, 0);
    cv_text(10, 4, &FONT_M, t, C_GRAY);
    put_value(t, p, want[p], 1);
    cv_text(10, 32, &FONT_L, t, C_WHITE);
    bar(72, 8, p, C_HI);
    if (how) {
        b = put_name(put_s(t, how == 1 ? "SILENT NOW: " : "HARD TO HEAR: "), q, 1);
        put_n(put_s(b, " IS AT "), want[q], 0);
        wrap(10, 92, 220, &FONT_B, 20, t, C_WHITE);
    } else
        wrap(10, 92, 220, &FONT_B, 20, SK_PAR[p].say, C_HI);
}

static void draw_rows(void)
{
    int k;
    for (k = 0; k < 4; k++) {
        int p = VOICE[ui.voice].first + 4 * ui.page + k;
        int32_t y = 2 + k * 36;
        char t[32];
        put_name(t, p, 0);
        cv_text(10, y, &FONT_XS, t, C_GRAY);
        put_value(t, p, want[p], 0);
        cv_text(230 - text_w(&FONT_B, t), y - 1, &FONT_B, t, want[p] == SK_PAR[p].def ? C_HI : C_WHITE);   /* white: moved */
        bar(y + 18, 6, p, C_HI);
    }
}

/* on the front page, which button has what */
static void draw_foot(void)
{
    static const char *const BTN[4] = { "FX", "SEL", "ENV", "LFO" };
    int k;
    cv_begin(240, 22, C_BLACK);
    if (ui.scr == SCR_PAGE && !ui.voice && ui.turned < 0)
        for (k = 0; k < 4; k++) {
            (void)cv_text(6 + 58 * k, 5, &FONT_T, BTN[k], C_GRAY);
            (void)cv_text(6 + 58 * k + text_w(&FONT_T, BTN[k]) + 3, 5, &FONT_T, VOICE[k + 1].name, C_HI);
        }
    cv_blit(0, 184);
}

static void draw_changed(void)
{
    int p, n = 0;
    char t[32];
    for (p = 0; p < NP; p++) {
        if (want[p] == SK_PAR[p].def)
            continue;
        if (n / LIST == ui.list) {
            int32_t y = 16 * (n % LIST);
            put_name(t, p, 1);
            cv_text(10, y, &FONT_XS, t, C_GRAY);
            put_value(t, p, want[p], 0);
            cv_text(230 - text_w(&FONT_XS, t), y, &FONT_XS, t, C_WHITE);
        }
        n++;
    }
    if (!n)
        wrap(10, 20, 220, &FONT_B, 20, "NOTHING. EVERY VALUE IS WHERE IT STARTED.", C_HI);
}

static void draw_save(void)
{
    int k;
    char t[48];
    for (k = 0; k < NSLOT; k++) {
        int32_t x = 10 + 28 * (k % 8), y = 4 + 30 * (k / 8);
        int full = (int)(set.used >> k & 1u);
        cv_rect(x, y, 24, 26, k == ui.sure ? C_WHITE : full ? C_AMB : C_LINE);
        put_n(t, k + 1, 0);
        cv_text(x + (24 - text_w(&FONT_XS, t)) / 2, y + 6, &FONT_XS, t, full || k == ui.sure ? C_BLACK : C_GRAY);
    }
    if (ui.sure >= 0) {
        put_s(put_n(put_s(t, "KEY "), ui.sure + 1, 0), " HAS A SOUND. PRESS IT AGAIN TO REPLACE.");
        wrap(10, 76, 220, &FONT_B, 20, t, C_WHITE);
    } else
        wrap(10, 76, 220, &FONT_B, 20, "PRESS A WHITE KEY TO KEEP THIS SOUND ON IT. SAVE AGAIN TO LEAVE.", C_HI);
}

static void draw_steps(void)
{
    int32_t i, s = ui.step, cw = 220 / 16;
    cv_begin(240, 20, C_BLACK);
    for (i = 0; i < 16; i++)
        cv_rect(10 + i * cw, 4, cw - 2, 12, i == s ? C_HI : i % 4 == 0 ? C_GRAY : C_LINE);
    cv_blit(0, 206);
}

static void draw(void)
{
    draw_head();
    cv_begin(240, 144, C_BLACK);         /* (the canvas holds no more) */
    if (ui.scr == SCR_SAVE)
        draw_save();
    else if (ui.scr == SCR_CHANGED)
        draw_changed();
    else if (ui.turned >= 0)
        draw_turned();
    else
        draw_rows();
    cv_blit(0, 40);
    draw_foot();
    draw_steps();
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.step = ui.turned = ui.sure = -1;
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
    if (shown_step != ui.step) {
        ui.step = shown_step;
        ui.redraw_steps = 1;
    }
    if (ui.redraw) {
        ui.redraw = ui.redraw_steps = 0;
        draw();
    } else if (ui.redraw_steps) {
        ui.redraw_steps = 0;
        draw_steps();
    }
}

#ifdef PLAT_HOST
/* the host's expect: any value by its name (tempo, kick.start) as the audio side has it; sound, clips, bad, step as every
 * sketch; solo; at (the sound we are on, 1..16); edited; changed (how many values are not at their default); quiet (0 what is turned
 * can be heard, 1 not, 2 hardly) */
int app_expect(const char *what, int *got)
{
    int p;
    for (p = 0; p < NP; p++)
        if (!strcmp(what, SK_PAR[p].name)) {
            *got = applied[p];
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
    else if (!strcmp(what, "quiet"))
        *got = ui.turned >= 0 ? quiet(ui.turned, &p) : 0;
    else
        return 0;
    return 1;
}
#endif
