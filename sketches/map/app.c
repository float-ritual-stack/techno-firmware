/* SPDX-License-Identifier: MPL-2.0 */
/* MAP's app: sketches/common/sk_app.c's knobs and contexts, with a screen of its own. The map (NOW, a disc; HEADING, a
 * ring, and a line between them while NOW travels), the four knobs, and the bar as it sounds: a row a voice, the step
 * that plays lit. The voices' names at the top light as they strike. The disc swells a little on the kick: no banners,
 * no shake. White keys strike the chord on a degree of E minor (map_key). Nothing is saved.
 *
 * Two contexts: app_frame (the main loop) writes the knobs and the keys as volatile wants; app_render (the audio
 * interrupt) owns the core, applies them at its block's start and copies out what the screen draws. Never sk_* from the UI. */

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;   /* the echoes' lines: the pool, not .bss */
static float sk_buf[2u * APP_BLOCK];     /* one block, stereo: static, not on the interrupt's stack */

static volatile int32_t want[4];         /* the main loop's knobs, in hundredths */
static volatile int32_t applied[4];      /* what the audio side last sent the core (the host's expect kN) */
static volatile uint8_t key_q[8];        /* white keys struck, for the audio side: the main loop writes key_w, it key_r */
static volatile uint32_t key_w, key_r;
/* what the screen draws, copied out by the audio side after each block */
static volatile int32_t shown_step = -1, shown_px, shown_py, shown_hx, shown_hy;   /* the map in thousandths */
static volatile uint32_t shown_mask[LN_N], shown_hits[4];
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;           /* app_panic: silence */
static float gain_now;

void app_init(void)
{
    int k;
    for (k = 0; k < SK_NK; k++)
        want[k] = applied[k] = (int32_t)(SK_DEF[k] * 100.0f + 0.5f);
    sk_init(&core, 1u, sk_mem);
    for (k = 0; k < SK_NK; k++)
        sk_set(&core, k, (float)applied[k] * 0.01f);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int k;
    for (k = 0; k < SK_NK; k++) {        /* the hand's wants, at the block's start */
        int32_t w = want[k];
        if (w != applied[k]) {
            applied[k] = w;
            sk_set(&core, k, (float)w * 0.01f);
        }
    }
    while (key_r != key_w) {             /* the keys struck since the last block */
        map_key(&core, key_q[key_r & 7u]);
        key_r++;
    }
    while (done < n) {
        uint32_t m = n - done > APP_BLOCK ? APP_BLOCK : n - done;
        sk_render(&core, sk_buf, m);
        for (i = 0; i < m; i++) {
            float l = sk_buf[2u * i], r = sk_buf[2u * i + 1u];
            gain_now += (gain - gain_now) * 0.004f;
            if (!(l - l == 0.0f) || !(r - r == 0.0f)) {   /* NaN or infinity: silence, never an undefined cast */
                out_bad++;
                l = r = 0.0f;
            }
            if (hush)
                l = r = 0.0f;
            if (l > 0.001f || l < -0.001f)
                out_sound = 1;
            if (l >= 1.0f || l <= -1.0f || r >= 1.0f || r <= -1.0f)
                out_clips++;
            l = l > 1.0f ? 1.0f : l < -1.0f ? -1.0f : l;
            r = r > 1.0f ? 1.0f : r < -1.0f ? -1.0f : r;
            lr[2u * (done + i)] = (int32_t)(l * gain_now);
            lr[2u * (done + i) + 1u] = (int32_t)(r * gain_now);
        }
        done += m;
    }
    shown_step = sk_step(&core);
    shown_px = (int32_t)(core.px * 1000.0f + 0.5f);
    shown_py = (int32_t)(core.py * 1000.0f + 0.5f);
    shown_hx = (int32_t)(core.hx * 1000.0f + 0.5f);
    shown_hy = (int32_t)(core.hy * 1000.0f + 0.5f);
    for (k = 0; k < LN_N; k++)
        shown_mask[k] = core.mask[k];
    for (k = 0; k < 4; k++)
        shown_hits[k] = core.hits[k];
}

void app_panic(void) { hush = 1; }

/* --------------------------------------------------------------------- UI --- */
#define MAP_X 8                          /* the map's square in the middle band (240 x 144 at y 30) */
#define MAP_Y 6
#define MAP_W 116
#define KN_X 138                         /* the knobs' column */

static const char *const VOICE[4] = { "KICK", "SUB", "HAT", "CHORD" };

static struct {
    int32_t step, px, py, hx, hy;        /* what was drawn */
    uint32_t hits[4], hit_at[4], lit, turned_at[4], klit, keys, pulse_at, drawn_at;
    int pulse;
    uint8_t redraw_top, redraw_mid, redraw_bars;
} ui;

static void int_text(int32_t v, char *b)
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

void app_say(const char *a, const char *b)   /* to a screen reader only: the screen has no banners */
{
    char t[48];
    uint32_t i = 0, j;
    if (!ann_on())
        return;
    for (j = 0; a && a[j] && i < 46u; j++)
        t[i++] = a[j];
    if (b && b[0] && i < 46u)
        t[i++] = ' ';
    for (j = 0; b && b[j] && i < 46u; j++)
        t[i++] = b[j];
    t[i] = 0;
    ann_say(t, 0, ANN_NOW);
}

static void input(void)
{
    static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
    uint32_t keys = plat_keys(), down = keys & ~ui.keys;
    int k;
    int32_t e;
    (void)plat_enc(EN_SELECT);           /* the others are drained: they do nothing here */
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    for (k = 0; k < 4; k++) {
        if ((e = plat_enc(EN_K1 + k)) == 0 || k >= SK_NK)
            continue;
        {
            /* a detent a hundredth turned slowly; three when it comes within 40 ms of the last, or with others in
             * the same frame: a fast sweep end to end is some 34 detents, a slow turn still lands on every value */
            static uint32_t enc_at[4];
            uint32_t t = plat_ms();
            int32_t mul = (e > 1 || e < -1 || (enc_at[k] && t - enc_at[k] < 40u)) ? 3 : 1, v = want[k] + e * mul;
            enc_at[k] = t;
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            if (v != want[k]) {
                char t[12];
                want[k] = v;
                ui.turned_at[k] = plat_ms();
                ui.redraw_mid = 1;
                int_text(v, t);
                app_say(SK_KNOB[k], t);
            }
        }
    }
    for (k = 0; k < 16; k++)             /* a white key: the chord on that degree */
        if ((down >> WHITE[k] & 1u) && key_w - key_r < 8u) {
            key_q[key_w & 7u] = (uint8_t)k;
            key_w++;
        }
    ui.keys = keys;
    plat_glow(1);
    plat_leds(shown_step >= 0 && shown_step % 4 == 0 ? 1u << B_PLAY : 0u, keys);   /* PLAY lights on the beat */
}

void app_input_only(void) { input(); }

static int32_t map_px(int32_t v) { return MAP_X + 4 + (MAP_W - 8) * v / 1000; }        /* thousandths to the screen */
static int32_t map_py(int32_t v) { return MAP_Y + MAP_W - 4 - (MAP_W - 8) * v / 1000; }

static void disc(int32_t x, int32_t y, int32_t r, int32_t r_in, uint16_t c)   /* r_in 0: filled; else a ring */
{
    int32_t dx, dy;
    for (dy = -r; dy <= r; dy++)
        for (dx = -r; dx <= r; dx++) {
            int32_t d = dx * dx + dy * dy;
            if (d <= r * r + r && (r_in == 0 || d > r_in * r_in))
                cv_pset(x + dx, y + dy, c);
        }
}

static void draw_top(void)
{
    int k;
    int32_t x = 236;
    cv_begin(240, 30, C_BLACK);
    cv_text(10, 7, &FONT_B, SK_TITLE, C_WHITE);
    for (k = 3; k >= 0; k--) {           /* the voices, right to left, lit as they strike */
        x -= text_w(&FONT_XS, VOICE[k]);
        cv_text(x, 10, &FONT_XS, VOICE[k], ui.lit >> k & 1u ? C_WHITE : C_DIM);
        x -= 8;
    }
    cv_blit(0, 0);
}

static void draw_mid(void)
{
    int32_t i, j, nx = map_px(ui.px), ny = map_py(ui.py), hx = map_px(ui.hx), hy = map_py(ui.hy);
    int k, there = ui.px == ui.hx && ui.py == ui.hy;
    cv_begin(240, 144, C_BLACK);
    cv_rect(MAP_X, MAP_Y, MAP_W, 1, C_LINE);  /* the map's frame and its nine nodes */
    cv_rect(MAP_X, MAP_Y + MAP_W - 1, MAP_W, 1, C_LINE);
    cv_rect(MAP_X, MAP_Y, 1, MAP_W, C_LINE);
    cv_rect(MAP_X + MAP_W - 1, MAP_Y, 1, MAP_W, C_LINE);
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            cv_rect(map_px(500 * i) - 1, map_py(500 * j) - 1, 3, 3, C_DIM);
    cv_text(MAP_X + 4, MAP_Y + 3, &FONT_XS, "TOP", C_DIM);
    cv_text(MAP_X + 4, MAP_Y + MAP_W - 16, &FONT_XS, "FLOOR", C_DIM);
    cv_text(MAP_X, MAP_Y + MAP_W + 3, &FONT_XS, "STRAIGHT", C_GRAY);
    cv_text(MAP_X + MAP_W - text_w(&FONT_XS, "BROKEN"), MAP_Y + MAP_W + 3, &FONT_XS, "BROKEN", C_GRAY);
    if (!there)                          /* the way still to go */
        cv_line(nx, ny, hx, hy, C_LINE);
    disc(hx, hy, 7, 5, there ? C_GRAY : C_AMB);   /* HEADING: a ring */
    disc(nx, ny, 4 + ui.pulse, 0, C_WHITE);       /* NOW: a disc, a little larger just after the kick */
    for (k = 0; k < SK_NK; k++) {        /* the knobs */
        int32_t y = MAP_Y + k * 28, v = want[k], w = 94 * v / 100;
        int lit = (int)(ui.klit >> k & 1u);
        char t[12];
        cv_text(KN_X, y, &FONT_XS, SK_KNOB[k], lit ? C_WHITE : C_GRAY);
        int_text(v, t);
        cv_text(KN_X + 94 - text_w(&FONT_XS, t), y, &FONT_XS, t, lit ? C_WHITE : C_HI);
        cv_rect(KN_X, y + 15, 94, 5, C_LINE);
        if (w > 0)
            cv_rect(KN_X, y + 15, w, 5, C_HI);
    }
    cv_text(KN_X, MAP_Y + 4 * 28 + 2, &FONT_XS, there ? "ARRIVED" : "ON THE WAY", there ? C_GRAY : C_AMB);
    cv_blit(0, 30);
}

static void draw_bars(void)              /* the bar as it sounds: a row a voice, the step playing lit */
{
    int32_t v, s, cw = 12, x0 = 46;
    cv_begin(240, 66, C_BLACK);
    for (v = 0; v < 4; v++) {
        int32_t y = 3 + v * 15;
        uint32_t m = v == 0 ? 0x1111u : shown_mask[v - 1];
        cv_text(4, y, &FONT_XS, VOICE[v], C_GRAY);
        for (s = 0; s < 16; s++) {
            int on = (int)(m >> s & 1u), now = s == ui.step;
            uint16_t c = on ? (now ? C_WHITE : C_HI) : (now ? C_GRAY : s % 4 == 0 ? C_LINE : C_BLACK);
            cv_rect(x0 + s * cw, y + 2, cw - 3, 9, c);
            if (!on && !now && s % 4)
                cv_rect(x0 + s * cw + 4, y + 6, 1, 1, C_LINE);
        }
    }
    cv_blit(0, 174);
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.step = -1;
    ui.px = ui.py = ui.hx = ui.hy = -1;
    ui.redraw_top = ui.redraw_mid = ui.redraw_bars = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms(), lit = 0, klit = 0;
    int k, pulse;
    input();
    ann_tick(now);
    for (k = 0; k < 4; k++) {            /* a voice that struck lights its name for 90 ms */
        uint32_t h = shown_hits[k];
        if (h != ui.hits[k]) {
            ui.hits[k] = h;
            ui.hit_at[k] = now;
            if (k == 0)
                ui.pulse_at = now;
        }
        if (ui.hit_at[k] && now - ui.hit_at[k] < 90u)
            lit |= 1u << k;
    }
    if (lit != ui.lit) {
        ui.lit = lit;
        ui.redraw_top = 1;
    }
    for (k = 0; k < SK_NK; k++)          /* a knob turned lights its label for a moment */
        if (ui.turned_at[k] && now - ui.turned_at[k] < 400u)
            klit |= 1u << k;
    pulse = ui.pulse_at && now - ui.pulse_at < 60u ? 2 : ui.pulse_at && now - ui.pulse_at < 120u ? 1 : 0;
    if (klit != ui.klit || pulse != ui.pulse || shown_px != ui.px || shown_py != ui.py || shown_hx != ui.hx ||
        shown_hy != ui.hy) {
        ui.klit = klit;
        ui.pulse = pulse;
        ui.px = shown_px;
        ui.py = shown_py;
        ui.hx = shown_hx;
        ui.hy = shown_hy;
        ui.redraw_mid = 1;
    }
    if (shown_step != ui.step) {
        ui.step = shown_step;
        ui.redraw_bars = 1;
    }
    if (ui.redraw_top) {
        ui.redraw_top = 0;
        draw_top();
    }
    if (ui.redraw_mid && now - ui.drawn_at >= 30u) {   /* at most every 30 ms */
        ui.redraw_mid = 0;
        ui.drawn_at = now;
        draw_mid();
    }
    if (ui.redraw_bars) {
        ui.redraw_bars = 0;
        draw_bars();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (what[0] == 'k' && what[1] >= '1' && what[1] <= '4' && !what[2])
        *got = what[1] - '1' < SK_NK ? applied[what[1] - '1'] : -1;
    else if (!strcmp(what, "step"))
        *got = shown_step;
    else if (!strcmp(what, "sound"))
        *got = (int)out_sound;
    else if (!strcmp(what, "clips"))
        *got = (int)out_clips;
    else if (!strcmp(what, "bad"))
        *got = (int)out_bad;
    else if (!strcmp(what, "nowx"))      /* the map in hundredths: NOW and the HEADING */
        *got = (shown_px + 5) / 10;
    else if (!strcmp(what, "nowy"))
        *got = (shown_py + 5) / 10;
    else if (!strcmp(what, "headx"))
        *got = (shown_hx + 5) / 10;
    else if (!strcmp(what, "heady"))
        *got = (shown_hy + 5) / 10;
    else if (!strcmp(what, "chords"))    /* the chord's strikes so far */
        *got = (int)shown_hits[3];
    else
        return 0;
    return 1;
}
#endif
