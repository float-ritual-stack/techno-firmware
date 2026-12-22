/* SPDX-License-Identifier: MPL-2.0 */
/* RECALL's app: sketches/common/sk_app.c with the loop and the slots on the screen and the keys as slots.
 * K1..K4 are WANDER, LENGTH, STRAY and SPACE, a detent a hundredth. The white keys are sixteen slots: an empty one tapped
 * keeps the loop now; a kept one tapped, or held and let go, comes back on the next bar line (a key held to cue the one
 * is a recall); held 2.5 s, longer than a bar, it keeps over what was there (never slot 1, the way home). The first three
 * black keys HOLD the sub, the perc and the ping. A kept slot's key is lit, and a held lane's.
 * The screen: the knobs (LENGTH as its cells), the loop as it is (a row a lane: a cell lit where it sounded last time
 * round, higher for a higher note, amber where WANDER wrote it in the last two bars, the cell being read underlined),
 * a held lane's name white with a bar beside it, the sixteen slots (a kept one grey, the one you came from bright, one on its way white) and
 * how many places sound otherwise than in that slot. No banners, no shake; PLAY lights on the beat. Nothing is saved.
 * Two contexts: app_frame (the main loop) writes volatile wants and a queue of key presses; app_render (the audio
 * interrupt) owns the core and sends a want only when it changed. Only the main loop writes want[]: a recall moves
 * LENGTH and STRAY in the core, and the main loop takes them back into want[] when it sees knob_gen move. */
#define SK_STEPS 16

static sk_core core;                     /* the audio interrupt's alone */
static float sk_mem[SK_MEM_FLOATS] PLAT_POOL;   /* the echo's lines and the slots: the pool, not .bss */
static float sk_buf[2u * APP_BLOCK];     /* one block, stereo: static, not on the interrupt's stack */

static volatile int32_t want[4];         /* the main loop's knobs, in hundredths */
static volatile int32_t applied[4];      /* the last want the audio side saw and sent the core (the host's expect kN) */
static volatile int32_t core_k[4];       /* the core's knobs after the last block, in hundredths (a recall moves two) */
static volatile int32_t shown_step = -1;
static volatile uint8_t shown_cell[RC_NL][RC_MAXL];   /* bit 7: written lately; bits 0..4: 0 silent, 1 + the note's place */
static volatile int32_t shown_cur[RC_NL], shown_len, shown_pend, shown_from, shown_away;
static volatile uint32_t shown_full, shown_held, shown_gen, shown_redraws, shown_jumps;
static volatile uint32_t out_sound, out_clips, out_bad;
static volatile uint32_t hush;           /* app_panic: silence */
static volatile uint8_t key_q[16];       /* key gestures for the audio side: (what << 4) | which */
static volatile uint32_t key_w, key_r;
static float gain_now;
enum { Q_KEEP = 1, Q_RECALL = 2, Q_HOLD = 3 };

void app_init(void)
{
    int k;
    for (k = 0; k < SK_NK; k++)
        want[k] = applied[k] = (int32_t)(SK_DEF[k] * 100.0f + 0.5f);
    sk_init(&core, 1u, sk_mem);
    for (k = 0; k < SK_NK; k++)
        sk_set(&core, k, (float)applied[k] * 0.01f);
    shown_pend = shown_from = -1;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    uint32_t i, done = 0, full = 0, held = 0;
    float gain = (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f;   /* MASTER: full scale is 2^23 */
    int k, l;
    for (k = 0; k < SK_NK; k++) {        /* the hand's wants, at the block's start: only one that changed is sent, so a
                                          * want the main loop has not yet taken back from a recall undoes nothing */
        int32_t w = want[k];
        if (w != applied[k]) {
            applied[k] = w;
            sk_set(&core, k, (float)w * 0.01f);
        }
    }
    while (key_r != key_w) {             /* the keys pressed since the last block */
        uint8_t q = key_q[key_r & 15u];
        if (q >> 4 == Q_KEEP)
            rc_keep(&core, q & 15);
        else if (q >> 4 == Q_RECALL)
            rc_recall(&core, q & 15);
        else if (q >> 4 == Q_HOLD)
            rc_hold(&core, q & 15);
        key_r++;
    }
    while (done < n) {
        uint32_t m = n - done > APP_BLOCK ? APP_BLOCK : n - done;
        sk_render(&core, sk_buf, m);
        for (i = 0; i < m; i++) {
            float l2 = sk_buf[2u * i], r = sk_buf[2u * i + 1u];
            gain_now += (gain - gain_now) * 0.004f;
            if (!(l2 - l2 == 0.0f) || !(r - r == 0.0f)) {   /* NaN or infinity: silence, never an undefined cast */
                out_bad++;
                l2 = r = 0.0f;
            }
            if (hush)
                l2 = r = 0.0f;
            if (l2 > 0.001f || l2 < -0.001f)
                out_sound = 1;
            if (l2 >= 1.0f || l2 <= -1.0f || r >= 1.0f || r <= -1.0f)
                out_clips++;
            l2 = l2 > 1.0f ? 1.0f : l2 < -1.0f ? -1.0f : l2;
            r = r > 1.0f ? 1.0f : r < -1.0f ? -1.0f : r;
            lr[2u * (done + i)] = (int32_t)(l2 * gain_now);
            lr[2u * (done + i) + 1u] = (int32_t)(r * gain_now);
        }
        done += m;
    }
    for (k = 0; k < SK_NK; k++)
        core_k[k] = (int32_t)(core.k[k] * 100.0f + 0.5f);
    shown_gen = core.knob_gen;           /* last: the main loop reads it, then core_k */
    shown_step = sk_step(&core);
    shown_len = core.len;
    for (l = 0; l < RC_NL; l++) {
        shown_cur[l] = core.cur[l];
        for (k = 0; k < core.len; k++)
            shown_cell[l][k] = (uint8_t)(core.out[l][k] |
                                         (core.fresh[l][k] && core.gstep + 1u - core.fresh[l][k] < 32u ? 128u : 0u));
        if (core.held[l])
            held |= 1u << l;
    }
    for (k = 0; k < RC_NSLOT; k++)
        if (core.slot_full[k])
            full |= 1u << k;
    shown_full = full;
    shown_held = held;
    shown_pend = core.pend;
    shown_from = core.from;
    shown_away = rc_away(&core);
    shown_redraws = core.redraws;
    shown_jumps = core.jumps;
}

void app_panic(void) { hush = 1; }

/* --------------------------------------------------------------------- UI --- */
static const uint8_t WHITE[16] = PLAT_WHITE_KEYS;
static const uint8_t BLACK[11] = PLAT_BLACK_KEYS;
#define HOLD_MS 2500u                    /* keep over: longer than a bar (1.97 s), so a key held to cue the one recalls */

static struct {
    int32_t step, len, pend, from, away;
    uint32_t full, held, keys, gen;
    uint32_t pressed_at[16];
    uint16_t fired;                      /* a slot key whose press already did its thing */
    uint32_t turned_at[4];
    uint32_t lit;                        /* knobs turned in the last 0.4 s: their labels white */
    uint8_t redraw, redraw_loop, redraw_slots;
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

static void cat(char *d, const char *s)  /* no libc */
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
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

static void queue(int what, int which)
{
    if (key_w - key_r < 16u) {
        key_q[key_w & 15u] = (uint8_t)(what << 4 | which);
        key_w++;
    }
}

static int32_t len_of(int32_t v)         /* LENGTH's cells, as the core rounds the knob */
{
    static const uint8_t L[RC_NLEN] = { 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 20, 24, 32 };
    return L[(v * (RC_NLEN - 1) + 50) / 100];
}

static void input(void)
{
    int k;
    int32_t e;
    uint32_t now = plat_ms(), keys = plat_keys(), down = keys & ~ui.keys, up = ui.keys & ~keys, lit = 0;
    if (shown_gen != ui.gen) {           /* a recall moved LENGTH and STRAY: the knobs go with it (endless encoders: the
                                          * hand turns on from there) */
        ui.gen = shown_gen;
        want[1] = core_k[1];
        want[2] = core_k[2];
        ui.redraw = 1;
    }
    (void)plat_enc(EN_SELECT);           /* the others are drained: they do nothing here */
    (void)plat_enc(EN_ALGO);
    (void)plat_enc(EN_PRESET);
    for (k = 0; k < 4; k++) {
        if ((e = plat_enc(EN_K1 + k)) == 0 || k >= SK_NK)
            continue;
        {
            int32_t v = want[k] + e;     /* a detent a hundredth; a fast turn brings more detents a frame */
            v = v < 0 ? 0 : v > 100 ? 100 : v;
            if (v != want[k]) {
                char t[12];
                want[k] = v;
                ui.turned_at[k] = now;
                ui.redraw = 1;
                int_text(k == 1 ? len_of(v) : v, t);
                app_say(SK_KNOB[k], t);
            }
        }
    }
    for (k = 0; k < 16; k++) {           /* the slots */
        uint32_t bit = 1u << WHITE[k];
        if (down & bit) {
            ui.pressed_at[k] = now;
            ui.fired &= (uint16_t)~(1u << k);
            if (!(shown_full >> k & 1u)) {   /* an empty slot: keep, now */
                queue(Q_KEEP, k);
                ui.fired |= (uint16_t)(1u << k);
                app_say("KEPT", 0);
            }
        } else if (k > 0 && keys & bit && !(ui.fired >> k & 1u) && now - ui.pressed_at[k] >= HOLD_MS) {
            queue(Q_KEEP, k);            /* held long: keep again, over it (slot 1 never) */
            ui.fired |= (uint16_t)(1u << k);
            app_say("KEPT", 0);
        } else if (up & bit && !(ui.fired >> k & 1u)) {
            queue(Q_RECALL, k);          /* a kept slot tapped or held and let go: back on the next bar line */
            app_say("BACK", 0);
        }
    }
    for (k = 0; k < RC_NL; k++)          /* HOLD a lane */
        if (down >> BLACK[k] & 1u)
            queue(Q_HOLD, k);
    ui.keys = keys;
    for (k = 0; k < 16; k++)             /* the kept slots' keys lit, and the held lanes' */
        if (shown_full >> k & 1u)
            lit |= 1u << WHITE[k];
    for (k = 0; k < RC_NL; k++)
        if (shown_held >> k & 1u)
            lit |= 1u << BLACK[k];
    plat_glow(1);
    plat_leds(shown_step >= 0 && shown_step % 4 == 0 ? 1u << B_PLAY : 0u, lit | keys);
}

void app_input_only(void) { input(); }

/* the knobs, two by two: name, value, bar. K1 and K2 at y 44..70, K3 and K4 at y 78..104 */
static void draw_knobs(void)
{
    int k;
    cv_begin(240, 66, C_BLACK);
    for (k = 0; k < SK_NK; k++) {
        int32_t x = 10 + (k & 1) * 115, y = 2 + (k >> 1) * 34, v = want[k], w = 105 * v / 100;
        int lit = (int)(ui.lit >> k & 1u);
        char t[16];
        cv_text(x, y, &FONT_XS, SK_KNOB[k], lit ? C_WHITE : C_GRAY);
        t[0] = 0;
        if (k == 0 && v >= 47 && v <= 53)
            cat(t, "LOCKED");            /* WANDER's middle */
        else
            int_text(k == 1 ? len_of(v) : v, t);
        cv_text(x + 105 - text_w(&FONT_XS, t), y, &FONT_XS, t, lit ? C_WHITE : C_HI);
        cv_rect(x, y + 16, 105, 7, C_LINE);
        if (k == 0)                      /* WANDER: a mark at the middle, the bar from it */
            cv_rect(x + 52, y + 14, 1, 11, C_GRAY);
        if (w > 0)
            cv_rect(x, y + 16, w, 7, C_HI);
    }
    cv_blit(0, 40);
}

/* the loop: a row a lane, the cells it has; a cell lit where it sounded, higher for a higher note */
#define LOOP_Y 108
#define LX 46
static void draw_loop(void)
{
    static const char *const ROW[RC_NL] = { "SUB", "PERC", "PING" };
    int l, i, L = ui.len;
    int32_t cw = 192 / (L > 0 ? L : 1);
    cv_begin(240, 70, C_BLACK);
    for (l = 0; l < RC_NL; l++) {
        int32_t y = 2 + l * 22;
        int held = (int)(ui.held >> l & 1u);
        cv_text(4, y + 2, &FONT_XS, ROW[l], held ? C_WHITE : C_GRAY);   /* a held lane: its name white, a bar beside it */
        if (held)
            cv_rect(LX - 6, y + 2, 3, 18, C_WHITE);
        for (i = 0; i < L; i++) {
            uint8_t s = shown_cell[l][i];
            int on = s & 31, nw = s >> 7;
            int32_t x = LX + i * cw, h = on ? (l == RC_PERC ? 14 : 6 + 2 * on) : 2, cwd = cw > 3 ? cw - 2 : cw - 1;
            uint16_t col = nw && !held ? C_AMB : on ? C_HI : C_LINE;
            if (h > 18)
                h = 18;
            cv_rect(x, y + 18 - h, cwd, h, col);
            if (i == shown_cur[l])
                cv_rect(x, y + 20, cwd, 2, C_WHITE);
        }
    }
    cv_blit(0, LOOP_Y);
}

/* the slots: sixteen, as the white keys lie; and how far the loop has gone from the one you came from */
#define SLOT_Y 182
static void draw_slots(void)
{
    int i;
    char t[24];
    cv_begin(240, 34, C_BLACK);
    for (i = 0; i < RC_NSLOT; i++) {
        int32_t x = 8 + i * 14;
        uint16_t col = i == ui.pend ? C_WHITE : i == ui.from ? C_HI : (ui.full >> i & 1u) ? C_GRAY : C_LINE;
        cv_rect(x, 2, 12, (ui.full >> i & 1u) || i == ui.pend ? 14 : 3, col);
    }
    t[0] = 0;
    if (ui.pend >= 0) {
        cat(t, "BACK TO ");
        int_text(ui.pend + 1, t + 8);
    } else if (ui.from >= 0) {
        char m[12];
        cat(t, "SLOT ");
        int_text(ui.from + 1, t + 5);
        if (ui.away == 0)
            cat(t, " AS KEPT");
        else {
            cat(t, ", ");
            int_text(ui.away, m);
            cat(t, m);
            cat(t, " MOVED");
        }
    }
    cv_text(8, 19, &FONT_XS, t, C_DIM);
    cv_blit(0, SLOT_Y);
}

static void draw_steps(void)
{
    int32_t i, s = ui.step, cw = 220 / SK_STEPS;
    cv_begin(240, 18, C_BLACK);
    for (i = 0; i < SK_STEPS; i++)
        cv_rect(10 + i * cw, 4, cw - 2, 10, i == s ? C_HI : i % 4 == 0 ? C_GRAY : C_LINE);
    cv_blit(0, 220);
}

static void draw(void)
{
    cv_begin(240, 40, C_BLACK);
    cv_text(10, 8, &FONT_B, SK_TITLE, C_WHITE);
    cv_text(100, 14, &FONT_XS, "KEEP WHAT COMES ROUND", C_DIM);
    cv_blit(0, 0);
    draw_knobs();
    draw_loop();
    draw_slots();
    draw_steps();
}

void app_ui_init(void)
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.step = -1;
    ui.pend = ui.from = -1;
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
    if (shown_step != ui.step || shown_len != ui.len || shown_held != ui.held) {
        ui.step = shown_step;
        ui.len = shown_len;
        ui.held = shown_held;
        ui.redraw_loop = 1;
    }
    if (shown_full != ui.full || shown_pend != ui.pend || shown_from != ui.from || shown_away != ui.away) {
        ui.full = shown_full;
        ui.pend = shown_pend;
        ui.from = shown_from;
        ui.away = shown_away;
        ui.redraw_slots = 1;
    }
    if (ui.redraw) {
        ui.redraw = ui.redraw_loop = ui.redraw_slots = 0;
        draw();
    } else {
        if (ui.redraw_loop) {
            ui.redraw_loop = 0;
            draw_loop();
            draw_steps();
        }
        if (ui.redraw_slots) {
            ui.redraw_slots = 0;
            draw_slots();
        }
    }
}

#ifdef PLAT_HOST
/* the host's expect: k1..k4, step, sound, clips, bad (as every sketch), and len (the loop's cells), full (the kept
 * slots, a bit each), pend (the slot on its way, 1..16, or 0), from (the slot last kept or recalled, 1..16, or 0), away
 * (cells away from it), held (the held lanes, a bit each), redraws and jumps (WANDER's work so far) */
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
    else if (!strcmp(what, "len"))
        *got = shown_len;
    else if (!strcmp(what, "full"))
        *got = (int)shown_full;
    else if (!strcmp(what, "pend"))
        *got = shown_pend + 1;
    else if (!strcmp(what, "from"))
        *got = shown_from + 1;
    else if (!strcmp(what, "away"))
        *got = shown_away;
    else if (!strcmp(what, "held"))
        *got = (int)shown_held;
    else if (!strcmp(what, "redraws"))
        *got = (int)shown_redraws;
    else if (!strcmp(what, "jumps"))
        *got = (int)shown_jumps;
    else
        return 0;
    return 1;
}
#endif
