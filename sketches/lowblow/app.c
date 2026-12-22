/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/lowblow/app.c - LOW BLOW's app, from sketches/common/sk_app.c: the four knobs (a detent a hundredth when
 * turned slowly; n detents in one frame go n(n+1)/2 hundredths, so a quick turn crosses the range, and out and back at the
 * same speed comes home), and a screen that shows what is playing: each voice's name lit while it sounds, its loop as
 * cells (lit: the step sounds as things stand; amber: its redraw was heard this time round; a mark under the step now;
 * the whomp on the bar's sixteen steps; under them CHITIN, a bar as long as it is near, or while the herald plays, TOK
 * and its figure), and one line that says how many redraws were heard in the last 8 bars. A
 * small square by the title brightens on each kick; nothing else moves. No banners, no shake, no pages. A white key strikes
 * the smear, its band low to high; nothing else is on the keys (two in one frame: the last, as one voice would). Nothing
 * is saved; every boot is the same groove, at home.
 * Part of the unity build (device/unity.c, host/plat_host.c), after the platform: gfx.c and announce.c are in scope.
 *
 * Two contexts: app_frame (the main loop) writes the knobs as volatile wants; app_render (the audio interrupt) owns the
 * core and applies them at the start of its block. Never call sk_* from the UI. */
#ifndef SK_STEPS
#define SK_STEPS 16
#endif

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS > 0 ? SK_MEM_FLOATS : 1] PLAT_POOL;   /* big memory: the pool, not .bss */
static float sk_buf[2u * APP_BLOCK];     /* one block, stereo: static, not on the interrupt's stack */

static volatile int32_t want[4];         /* the main loop's knobs, in hundredths */
static volatile int32_t applied[4];      /* what the audio side last sent the core (the host's expect kN) */
static volatile int32_t shown_step = -1; /* the groove's step, for the screen */
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;           /* app_panic: silence */
static volatile uint32_t sh_on[LB_NLOOP], sh_fresh[LB_NLOOP], sh_hits[LB_NV];   /* the core as the screen sees it */
static volatile int32_t sh_pos[LB_NLOOP] = { -1, -1, -1 };
static volatile int32_t sh_changes = -1; /* redraws heard in the last 8 bars; -1: DRIFT at 0 */
static volatile int32_t sh_tok, sh_near; /* the herald is up (sh_tok_on is its figure); how near CHITIN is, % */
static volatile uint32_t sh_tok_on;
static volatile int32_t key_want, key_seq; /* a white key, from the main loop */
static int32_t key_done;
static float gain_now;

void app_init(void)
{
    int k;
    for (k = 0; k < SK_NK; k++)
        want[k] = applied[k] = (int32_t)(SK_DEF[k] * 100.0f + 0.5f);
    sk_init(&core, 1u, SK_MEM_FLOATS > 0 ? sk_mem : 0);
    for (k = 0; k < SK_NK; k++)
        sk_set(&core, k, (float)applied[k] * 0.01f);
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int k;
    if (key_seq != key_done) {           /* a white key: the smear, now */
        key_done = key_seq;
        lb_key(&core, key_want);
    }
    for (k = 0; k < SK_NK; k++) {        /* the hand's wants, at the block's start */
        int32_t w = want[k];
        if (w != applied[k]) {
            applied[k] = w;
            sk_set(&core, k, (float)w * 0.01f);
        }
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
    {
        lb_view v;
        lb_view_of(&core, &v);
        for (k = 0; k < LB_NLOOP; k++) {
            sh_on[k] = v.on[k];
            sh_fresh[k] = v.fresh[k];
            sh_pos[k] = v.pos[k];
        }
        for (k = 0; k < LB_NV; k++)
            sh_hits[k] = v.hits[k];
        sh_changes = lb_changes(&core);
        sh_tok = v.tok;
        sh_tok_on = v.tok_on;
        sh_near = (int32_t)(v.near * 100.0f + 0.5f);
    }
}

void app_panic(void) { hush = 1; }

/* --------------------------------------------------------------------- UI --- */
static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;

static struct {
    int32_t step;                        /* the step drawn */
    uint32_t keys;                       /* the keys held last frame */
    uint32_t seen[LB_NV], lit_at[LB_NV]; /* each voice's strikes as last seen, and when it last sounded */
    uint32_t voices;                     /* the voices lit on the screen */
    int32_t changes, tok, near;
    uint32_t turned_at[4];
    uint32_t lit;                        /* knobs turned in the last 0.4 s: their labels white */
    uint8_t redraw, redraw_steps, redraw_title;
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
    int k;
    int32_t e;
    (void)plat_enc(EN_SELECT);           /* the others are drained: they do nothing here */
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    for (k = 0; k < 4; k++) {
        if ((e = plat_enc(EN_K1 + k)) == 0 || k >= SK_NK)
            continue;
        {
            int32_t v = want[k] + e * (1 + (e < 0 ? -e : e)) / 2;   /* 1, 2, 3 detents a frame: 1, 3, 6 */
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            if (v != want[k]) {
                char t[12];
                want[k] = v;
                ui.turned_at[k] = plat_ms();
                ui.redraw = 1;
                int_text(v, t);
                app_say(SK_KNOB[k], t);
            }
        }
    }
    {                                    /* a white key pressed: the smear, its band by the key */
        uint32_t keys = plat_keys(), down = keys & ~ui.keys;
        ui.keys = keys;
        for (k = 0; k < 16; k++)
            if (down >> WHITE[k] & 1u) {
                key_want = k;
                key_seq = key_seq + 1;
            }
    }
    plat_glow(1);
    plat_leds(shown_step >= 0 && shown_step % 4 == 0 ? 1u << B_PLAY : 0u, 0);   /* PLAY lights on the beat */
}

void app_input_only(void) { input(); }

/* the knobs, two by two: a label, its value, a bar (K1's row is at y 44..66: tests/sketch_emu_test.mjs reads 48..76) */
static void draw_knobs(void)
{
    int k;
    cv_begin(240, 62, C_BLACK);
    for (k = 0; k < SK_NK; k++) {
        int32_t x = 10 + (k & 1) * 118, y = 2 + (k >> 1) * 30, v = want[k], w = 102 * v / 100;
        int lit = (int)(ui.lit >> k & 1u);
        char t[12];
        cv_text(x, y, &FONT_XS, SK_KNOB[k], lit ? C_WHITE : C_GRAY);
        int_text(v, t);
        cv_text(x + 102 - text_w(&FONT_XS, t), y, &FONT_XS, t, lit ? C_WHITE : C_HI);
        cv_rect(x, y + 16, 102, 6, C_LINE);
        if (w > 0)
            cv_rect(x, y + 16, w, 6, C_HI);
    }
    cv_blit(0, 42);
}

/* the loops: KICK, HATS, WHOMP and SMEAR, each a row of its steps; the name lit while the voice sounds. Under them
 * CHITIN: a bar as long as it is near, its name lit while it clicks near enough to hear; or, while the herald plays,
 * TOK and this bar's figure as it stands */
static void draw_loops(void)
{
    static const char *const NAME[4] = { "KICK", "HATS", "WHOMP", "SMEAR" };
    static const int LEN[4] = { 16, 16, 16, 5 };
    int r, i;
    cv_begin(240, 100, C_BLACK);
    for (r = 0; r < 5; r++) {
        int32_t y = r * 20, cw, pos;
        uint32_t on, fr;
        int lit, len;
        if (r == 4) {
            if (!sh_tok) {
                int32_t w = 184 * sh_near / 100;
                cv_text(6, y, &FONT_XS, "CHITIN", (ui.voices >> LB_V_CH & 1u) ? C_WHITE : C_GRAY);
                cv_rect(50, y + 2, 184, 12, C_LINE);
                if (w > 0)
                    cv_rect(50, y + 2, w, 12, C_DIM);
                continue;
            }
            len = 16;
            pos = sh_pos[LB_HATS];
            on = sh_tok_on;
            fr = 0;
            lit = (int)(ui.voices >> LB_V_TOK & 1u);
            cv_text(6, y, &FONT_XS, "TOK", lit ? C_WHITE : C_GRAY);
        } else {
            len = LEN[r];
            pos = r == 0 ? sh_pos[LB_HATS] : sh_pos[r - 1];
            on = r == 0 ? 0x1111u : sh_on[r - 1];
            fr = r == 0 ? 0u : sh_fresh[r - 1];
            lit = r == 0 ? (int)(ui.voices & 1u)
                : r == 1 ? (int)((ui.voices >> LB_V_HAT | ui.voices >> LB_V_TICK) & 1u)
                : r == 2 ? (int)(ui.voices >> LB_V_LOW & 1u) : (int)(ui.voices >> LB_V_SM & 1u);
            cv_text(6, y, &FONT_XS, NAME[r], lit ? C_WHITE : C_GRAY);
        }
        cw = 184 / len;
        for (i = 0; i < len; i++) {
            int32_t x = 50 + i * cw;
            uint16_t col = (on >> i & 1u) ? ((fr >> i & 1u) ? C_AMB : C_HI) : ((fr >> i & 1u) ? C_DIM : C_LINE);
            cv_rect(x, y + 2, cw - 2, 12, col);
            if (i == pos)
                cv_rect(x, y + 15, cw - 2, 2, C_WHITE);
        }
    }
    cv_blit(0, 106);
}

/* what DRIFT has done, in words: the redraws heard in the last 8 bars, counted, not foretold */
static void draw_heading(void)
{
    char t[40], n[12];
    int32_t p = ui.changes, i = 0, j;
    const char *a, *b;
    cv_begin(240, 24, C_BLACK);
    if (p < 0) {
        a = "LOCKED: THE LOOPS REPEAT";
        b = "";
        n[0] = 0;
    } else {
        a = "";
        int_text(p, n);
        b = p == 1 ? " CHANGE IN THE LAST 8 BARS" : " CHANGES IN THE LAST 8 BARS";
    }
    for (j = 0; a[j] && i < 38; j++)
        t[i++] = a[j];
    for (j = 0; n[j] && i < 38; j++)
        t[i++] = n[j];
    for (j = 0; b[j] && i < 38; j++)
        t[i++] = b[j];
    t[i] = 0;
    cv_text(10, 4, &FONT_XS, t, C_GRAY);
    cv_blit(0, 214);
}

static void draw_title(int kick_lit)
{
    cv_begin(240, 36, C_BLACK);
    cv_text(10, 8, &FONT_B, SK_TITLE, C_WHITE);
    cv_rect(222, 14, 8, 8, kick_lit ? C_HI : C_LINE);   /* the kick: brightens, falls back. Nothing shakes */
    cv_blit(0, 0);
}

static void draw(void)
{
    draw_title((int)(ui.voices & 1u));
    draw_knobs();
    draw_loops();
    draw_heading();
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.step = -1;
    ui.redraw = 1;
}

void app_frame(void)
{
    uint32_t now = plat_ms(), lit = 0;
    int k;
    input();
    ann_tick(now);
    for (k = 0; k < SK_NK; k++)          /* a knob turned lights its label for a moment */
        if (ui.turned_at[k] && now - ui.turned_at[k] < 400u)
            lit |= 1u << k;
    if (lit != ui.lit) {
        ui.lit = lit;
        ui.redraw = 1;
    }
    {                                    /* what sounded in the last 150 ms */
        uint32_t v = 0;
        for (k = 0; k < LB_NV; k++) {
            uint32_t h = sh_hits[k];
            if (h != ui.seen[k]) {
                ui.seen[k] = h;
                ui.lit_at[k] = now | 1u;
            }
            if (ui.lit_at[k] && now - ui.lit_at[k] < 150u)
                v |= 1u << k;
        }
        if (sh_near < 25)                /* CHITIN far off is not lit: its name lights when it can be heard */
            v &= ~(1u << LB_V_CH);
        if ((v ^ ui.voices) & 1u)
            ui.redraw_title = 1;
        if (v != ui.voices)
            ui.redraw_steps = 1;
        ui.voices = v;
    }
    if (sh_changes != ui.changes) {
        ui.changes = sh_changes;
        ui.redraw = 1;
    }
    if (sh_tok != ui.tok || sh_near / 3 != ui.near / 3) {   /* CHITIN's bar, a step of some 5 px */
        ui.tok = sh_tok;
        ui.near = sh_near;
        ui.redraw_steps = 1;
    }
    if (shown_step != ui.step) {
        ui.step = shown_step;
        ui.redraw_steps = 1;
    }
    if (ui.redraw) {
        ui.redraw = ui.redraw_steps = ui.redraw_title = 0;
        draw();
    } else {
        if (ui.redraw_title) {
            ui.redraw_title = 0;
            draw_title((int)(ui.voices & 1u));
        }
        if (ui.redraw_steps) {
            ui.redraw_steps = 0;
            draw_loops();
        }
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
    else if (!strcmp(what, "smears"))    /* the smear's strikes, the loop's and the keys' */
        *got = (int)sh_hits[LB_V_SM];
    else if (!strcmp(what, "whomps"))
        *got = (int)sh_hits[LB_V_LOW];
    else if (!strcmp(what, "toks"))      /* the herald's knocks */
        *got = (int)sh_hits[LB_V_TOK];
    else if (!strcmp(what, "clicks"))    /* CHITIN's clicks, near or far */
        *got = (int)sh_hits[LB_V_CH];
    else if (!strcmp(what, "near"))      /* how near CHITIN is, % */
        *got = (int)sh_near;
    else if (!strcmp(what, "kicks"))
        *got = (int)sh_hits[LB_V_KICK];
    else
        return 0;
    return 1;
}
#endif
