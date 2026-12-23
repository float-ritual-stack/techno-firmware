/* SPDX-License-Identifier: MPL-2.0 */
/* FLIP: scenes, one after the other. A scene is a whole sketch and keeps its sounds, its picture, its pages and its white keys.
 *   OCT- OCT+     the scene before, the scene after. The hands and the screen go there at once; the sound follows from the next bar, over
 *                 eight bars. The same again: hurry, done in a bar. The other one: turn back
 *   OCT, held     the join itself: K1 by hand (leave it half way and both stay), K2 how many bars, K3 one tempo and key for all or
 *                 each its own, K4 how much of the room
 *   REC, held     break what is there: SINE WALL does it its own way; WOE and GNOMON lose their low end and go into the room, and what is
 *                 turned meanwhile springs back. Let go: it lands on the next beat
 * All the other buttons are the scene's. The strip at the top is FLIP's: which scene, how far in the join, how busy the chip is.
 * Two contexts, as everywhere here: the audio interrupt has the joins, app_frame writes what it wants of them. */
#include "p_math.h"
#include "scene.h"
#ifdef PLAT_HOST
#include <stdlib.h>
#endif

#define STRIP 12                         /* rows the tabs take; each scene gives up as many (its drop) */
#define SWAP 353u                        /* the low end changes hands in 8 ms */

static const scene *const SCENE[FL_SCENES] = { &SCENE_SINEWALL, &SCENE_WOE, &SCENE_GNOMON };

static fl_core core;
static int16_t echo[FL_ECHO] PLAT_SPARE;   /* outside the SRAM's budget, which the three scenes and the screen fill */
static int32_t buf[2][2u * FL_CHUNK];
static float fbuf[2][2u * FL_CHUNK], out[2u * FL_CHUNK];

/* what the main loop wants of the joins */
static volatile int32_t w_to = -1, w_way = 1, w_one = 1, w_wreck;   /* w_way: 1 on, -1 back, 0 by hand. w_wreck: 1 + the scene */
static volatile float w_bars = 8.0f, w_hand, w_room = 0.7f;

/* the audio interrupt's */
static volatile int32_t cur, nxt = -1;   /* the scene there; the one coming */
static volatile float pos;               /* 0 all of cur .. 1 all of nxt */
static int32_t low_of, wrecked;          /* whose low end it is */
static struct { int32_t bpm, key, own[2], set; } one;
static float gain_now;
static volatile uint32_t out_sound, out_clips, joins;

static struct {
    int32_t hand, dir, queue, dial;      /* the scene the hands are on; the way of the last flip; one more to come; the dial being turned */
    uint32_t btn, down_at, drawn_at, turned_at, seen, note_at;
    uint8_t open, used, rec, full;       /* the join's page is up; an OCT that was held for it; full: the chip was too busy */
    int32_t bars;
} ui;

static float along(void) { return pos > 1.0f ? 1.0f : pos; }   /* (it runs on past its end while the one that comes has no kick yet) */
static float bar_len(void) { return 44100.0f * 240.0f / (float)(one.bpm < 40 ? 40 : one.bpm); }

/* one tempo and one key: whoever's was changed (by a hand, by a sound brought back, by the piece) changes the rest */
static void follow(int fresh)            /* fresh: nxt has only just come */
{
    int32_t s[2], k, t;
    s[0] = cur;
    s[1] = nxt;
    if (w_one) {
        for (k = 0; k < (fresh ? 1 : 2); k++) {
            if (s[k] < 0)
                continue;
            t = SCENE[s[k]]->tempo();
            if (t != one.bpm)
                one.bpm = t < FL_LO ? FL_LO : t > FL_HI ? FL_HI : t;
            t = SCENE[s[k]]->key();
            if (t != one.key)
                one.key = t;
        }
        for (k = 0; k < FL_SCENES; k++) {   /* the ones asleep too: their screens say what they will play at */
            SCENE[k]->set_tempo(one.bpm);
            SCENE[k]->set_key(one.key);
        }
    } else if (nxt < 0)
        one.bpm = SCENE[cur]->tempo();
    else {                               /* each its own: from one tempo to the other as the join goes */
        for (k = 0; k < 2; k++) {
            t = SCENE[s[k]]->tempo();
            if (fresh || t != one.set)
                one.own[k] = t;
        }
        t = (int32_t)((float)one.own[0] + (float)(one.own[1] - one.own[0]) * along() + 0.5f);
        one.bpm = one.set = t < FL_LO ? FL_LO : t > FL_HI ? FL_HI : t;
        SCENE[s[0]]->set_tempo(one.set);
        SCENE[s[1]]->set_tempo(one.set);
    }
    fl_tempo(&core, (float)one.bpm);
}

static void end_join(int32_t stays, int32_t goes)
{
    if (!w_one) {                        /* each has its own back */
        SCENE[cur]->set_tempo(one.own[0]);
        SCENE[nxt]->set_tempo(one.own[1]);
    }
    fl_low(&core, stays, 1.0f, 0);
    core.st[goes].g = 0.0f;
    cur = stays;
    nxt = -1;
    low_of = stays;
    pos = 0.0f;
    w_to = -1;
    joins++;
}

static uint32_t least(uint32_t a, uint32_t b) { return a < b ? a : b; }

/* the low end belongs to one at a time, and changes hands on a beat of the one that gets it */
static void lows(float step)
{
    int32_t to = nxt >= 0 && pos + (w_way > 0 ? 0.5f * step * bar_len() * 0.25f : 0.0f) >= 0.5f ? nxt : cur, broken = w_wreck - 1;
    uint32_t n;
    if (nxt >= 0 && core.st[to].floor < 0.03f && core.st[cur + nxt - to].floor > 0.06f)
        to = cur + nxt - to;             /* its kick is away for some bars: the other one's holds the floor */
    if (broken >= 0 && broken == wrecked - 1 && low_of == to)
        return;
    if (broken >= 0) {                   /* it goes at once */
        if (wrecked != broken + 1)
            fl_low(&core, broken, 0.0f, 2000u);
        wrecked = broken + 1;
        low_of = to;
        return;
    }
    if (low_of == to && !wrecked)
        return;
    n = SCENE[to]->to_line(1);
    if (n > SWAP)
        return;
    if (low_of != to)
        fl_low(&core, low_of, 0.0f, n);
    fl_low(&core, to, 1.0f, n);
    low_of = to;
    wrecked = 0;
}

static void chunk(int32_t *lr, uint32_t m, float gain)
{
    fl_in in[2];
    uint32_t i;
    int k;
    float bars = w_bars < 0.25f ? 0.25f : w_bars, step = 1.0f / (bars * bar_len());
    lows(step);
    for (k = 0; k < 2; k++) {
        int32_t s = k ? nxt : cur;
        in[k].i = s;
        if (s < 0)
            continue;
        SCENE[s]->render(buf[k], m, 4096u);
        for (i = 0; i < 2u * m; i++)
            fbuf[k][i] = (float)buf[k][i] * (SCENE[s]->level / FL_FULL);
        in[k].x = fbuf[k];
        in[k].u = nxt < 0 ? 1.0f : k ? pos : 1.0f - pos;
        in[k].more = w_wreck == s + 1 && !SCENE[s]->wrecks ? 0.6f : 0.0f;
    }
    core.amount = w_room;
    fl_mix(&core, in, out, m);
    for (i = 0; i < 2u * m; i++) {
        float x = out[i];
        if (!(i & 1u))
            gain_now += (gain - gain_now) * 0.004f;
        out_clips += x >= 1.0f || x <= -1.0f;
        x = x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x;
        lr[i] = (int32_t)(x * gain_now * FL_FULL);
    }
    if (nxt >= 0) {
        float p = pos, d = w_hand - p, most = (float)m / 11025.0f;   /* by hand: all the way in a quarter of a second, no faster */
        p += w_way ? (float)w_way * step * (float)m : d > most ? most : d < -most ? -most : d;
        pos = p;
        if (p >= 1.0f && (w_way || w_hand >= 1.0f) && (low_of == nxt || p > 1.5f))
            end_join(nxt, cur);
        else if (p <= 0.0f && (w_way < 0 || (!w_way && w_hand <= 0.0f)) && low_of == cur)
            end_join(cur, nxt);
        else
            pos = p < 0.0f ? 0.0f : p;
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master)
{
    float gain = (float)master * (1.0f / 4096.0f);
    uint32_t done = 0, i;
    follow(0);
    while (done < n) {
        uint32_t m = n - done;
        int32_t to = w_to;
        if (nxt < 0 && to >= 0 && to != cur) {   /* a flip waits for the bar's line */
            uint32_t at = SCENE[cur]->to_line(4);
            if (at == 0) {
                nxt = to;
                pos = 0.0f;
                follow(1);
                SCENE[to]->from_bar();
                fl_low(&core, to, 0.0f, 0);
                core.st[to].g = 0.0f;
                core.st[to].s = 0.0f;
            } else
                m = least(m, at);
        }
        if (nxt < 0 && !w_wreck && !wrecked && low_of == cur && fl_idle(&core, cur)) {
            int32_t *o = lr + 2u * done;
            float level = SCENE[cur]->level;
            SCENE[cur]->render(o, m, 4096u);     /* one scene, as it is by itself, at its level */
            for (i = 0; i < 2u * m; i++) {
                if (!(i & 1u))
                    gain_now += (gain - gain_now) * 0.004f;
                o[i] = (int32_t)((float)o[i] * gain_now * level);
                out_sound |= o[i] != 0;
            }
            done += m;
            continue;
        }
        m = least(m, FL_CHUNK);
        chunk(lr + 2u * done, m, gain);
        done += m;
    }
}

void app_panic(void)
{
    int k;
    for (k = 0; k < FL_SCENES; k++)
        SCENE[k]->panic();
}

void app_init(void)
{
    int k;
    ui.hand = 0;
    cur = 0;
    fl_init(&core, echo);
    for (k = 0; k < FL_SCENES; k++)
        SCENE[k]->init();
#ifdef PLAT_HOST
    if (getenv("FLIP_START"))            /* the checks: open in another scene (tests/check.sh) */
        cur = ui.hand = atoi(getenv("FLIP_START"));
#endif
    low_of = cur;
    core.st[cur].g = core.st[cur].c = 1.0f;
    one.bpm = SCENE[cur]->tempo();
    one.key = SCENE[cur]->key();
}

/* ------------------------------------------------------------- what the scenes draw with --- */

uint16_t *const fs_px = cv_px;
const uint16_t *const fs_pal = pal;
const felucca_font_t *fs_font(int i) { return i == 0 ? &FONT_T : i == 1 ? &FONT_XS : i == 2 ? &FONT_B : &FONT_M; }
uint32_t fs_h(void) { return cv_h; }
void fs_begin(uint32_t w, uint32_t h, uint16_t bg) { cv_begin(w, h, bg); }
void fs_pset(int32_t x, int32_t y, uint16_t c) { cv_pset(x, y, c); }
void fs_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c) { cv_rect(x, y, w, h, c); }
void fs_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c) { cv_line(x0, y0, x1, y1, c); }
int32_t fs_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c) { return cv_text(x, y, f, s, c); }
int32_t fs_text_w(const felucca_font_t *f, const char *s) { return text_w(f, s); }
int fs_ann_on(void) { return ann_on(); }
void fs_ann_say(const char *a, const char *b, uint32_t flags) { ann_say(a, b, flags); }

/* a scene's canvas, for row y of its own 240: the rows it gives up are taken out, and it goes under the tabs. (All are 240 wide) */
void fs_blit(uint32_t x, uint32_t y)
{
    const uint8_t *drop = SCENE[ui.hand]->drop;
    uint32_t r, i, k, to = 0, before = 0;
    for (k = 0; k < STRIP; k++)
        before += drop[k] < y;
    for (r = 0; r < cv_h; r++) {
        int gone = 0;
        for (k = 0; k < STRIP; k++)
            gone |= drop[k] == y + r;
        if (gone)
            continue;
        if (to != r)
            for (i = 0; i < cv_w; i++)
                *(volatile uint16_t *)&cv_px[to * cv_w + i] = cv_px[r * cv_w + i];
        to++;
    }
    if (to)
        lcd_blit(x, STRIP + y - before, cv_w, to, cv_px);
}

#define OCTS (1u << B_OCTDN | 1u << B_OCTUP)
uint32_t fs_buttons(void) { return plat_buttons() & ~OCTS; }
uint32_t fs_keys(void) { return plat_keys(); }
int32_t fs_enc(int role) { return plat_enc(role); }

static uint32_t octs(void)               /* the way it is going, blinking; the two of them glow */
{
    if (w_to < 0 || (w_way && plat_ms() / 200u % 2u))
        return 0;
    return w_way == 0 ? OCTS : (w_way > 0) == (ui.dir > 0) ? 1u << B_OCTUP : 1u << B_OCTDN;
}

void fs_lights(uint32_t buttons, uint32_t keys, uint32_t dim_buttons, uint32_t dim_keys, int glow)
{
    plat_lights((buttons & ~OCTS) | octs(), keys, dim_buttons | OCTS, dim_keys, glow);
}
void fs_leds(uint32_t buttons, uint32_t keys) { plat_leds((buttons & ~OCTS) | octs(), keys); }

/* ------------------------------------------------------------------- the tabs --- */
static char *put_s(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    *b = 0;
    return b;
}

static char *put_n(char *b, uint32_t v)
{
    char t[12];
    int n = 0;
    do
        t[n++] = (char)('0' + v % 10u);
    while (v /= 10u);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}

void app_say(const char *a, const char *b) { if (ann_on()) ann_say(a, b, ANN_NOW); }

static uint16_t tint(const scene *s, uint32_t of8) { return RGB(s->rgb[0] * of8 / 8u, s->rgb[1] * of8 / 8u, s->rgb[2] * of8 / 8u); }

static void draw_strip(void)
{
    char t[24], *b;
    int32_t x = 0, w, k, p = nxt >= 0 ? (int32_t)(along() * 256.0f) : 0, to = w_to;
    uint32_t cpu = plat_cpu_pct(), sum;
    SCENE[ui.hand]->where(t);
    sum = (uint32_t)ui.hand * 7u + (uint32_t)(cur * 31 + (to + 1) * 131 + p * 1031) + cpu * 300007u + (uint32_t)(t[0] * 3 + (t[0] ? t[1] : 0)) * 7000003u +
          (to >= 0 && nxt < 0 ? plat_ms() / 250u % 2u : 0u) * 11u + ui.full * 977u + 1u;
    if (sum == ui.seen)
        return;
    ui.seen = sum;
    cv_begin(240, STRIP, C_BLACK);
    for (k = 0; k < FL_SCENES; k++) {    /* the one the hands are on is a full tab; one that sounds has a line under it, as long as it is there */
        const scene *s = SCENE[k];
        int32_t there = to < 0 ? (k == cur ? 256 : 0) : k == cur ? 256 - p : k == to ? p : 0;
        w = text_w(&FONT_T, s->name) + 8;
        if (k == ui.hand)
            cv_rect(x, 0, w, STRIP, tint(s, 8));
        cv_text(x + 4, 0, &FONT_T, s->name, k == ui.hand ? C_BLACK : there ? tint(s, 8) : C_GRAY);
        if (to >= 0) {
            if (nxt < 0 && k == to && plat_ms() / 250u % 2u)
                there = 256;             /* it waits for the bar */
            cv_rect(x, STRIP - 2, w, 2, C_LINE);
            cv_rect(x, STRIP - 2, w * there / 256, 2, C_WHITE);
        }
        x += w + 2;
    }
    b = put_s(put_n(t + 14, cpu), "%");  /* how much of its time the chip spends on the sound */
    (void)b;
    w = 239 - text_w(&FONT_T, t + 14);
    cv_text(w, 0, &FONT_T, t + 14, cpu > 85u || ui.full ? RGB(255, 80, 60) : C_GRAY);
    if (t[0])
        cv_text(w - 8 - text_w(&FONT_T, t), 0, &FONT_T, t, C_HI);
    lcd_blit(0, 0, 240, STRIP, cv_px);
}

/* ------------------------------------------------------------------- the join's page --- */
static void draw_join(void)
{
    static const char *const NAME[4] = { "BY HAND", "BARS", "TEMPO, KEY", "ROOM" };
    char t[4][16], l[48], *b;
    int32_t k, y, p = (int32_t)(100.0f * (w_to < 0 ? 0.0f : nxt < 0 ? 0.0f : along())), to = w_to >= 0 ? w_to : (cur + ui.dir + FL_SCENES) % FL_SCENES;
    put_s(put_n(t[0], (uint32_t)p), "%");
    put_n(t[1], (uint32_t)ui.bars);
    put_s(t[2], w_one ? "ONE FOR ALL" : "EACH ITS OWN");
    put_s(put_n(t[3], (uint32_t)(100.0f * w_room + 0.5f)), "%");
    cv_begin(240, 240 - STRIP, C_BLACK);
    b = put_s(put_s(l, SCENE[cur]->name), "  >  ");
    put_s(b, SCENE[to]->name);
    cv_text(8, 6, &FONT_B, l, C_WHITE);
    cv_text(8, 26, &FONT_T, "TAP OCT: GO.  AGAIN: HURRY.  THE OTHER ONE: BACK", C_GRAY);
    cv_rect(8, 46, 224, 6, C_LINE);
    cv_rect(8, 46, 224 * p / 100, 6, tint(SCENE[to], 8));
    for (k = 0; k < 4; k++) {
        y = 66 + 40 * k;
        l[0] = 'K';
        l[1] = (char)('1' + k);
        l[2] = 0;
        cv_text(8, y + 2, &FONT_XS, l, C_DIM);
        cv_text(34, y + 2, &FONT_XS, NAME[k], C_GRAY);
        cv_text(232 - text_w(&FONT_B, t[k]), y, &FONT_B, t[k], ui.dial == k ? C_WHITE : C_HI);
    }
    cv_text(34, 66 + 18, &FONT_T, "STOP HALF WAY AND BOTH STAY", C_DIM);
    cv_text(34, 106 + 18, &FONT_T, "HOW LONG A TAP TAKES", C_DIM);
    cv_text(34, 146 + 18, &FONT_T, w_one ? "TURN IT IN ONE, IT TURNS IN ALL" : "THE TEMPO GLIDES OVER THE JOIN", C_DIM);
    cv_text(34, 186 + 18, &FONT_T, "THE ECHO THEY SINK INTO", C_DIM);
    lcd_blit(0, STRIP, 240, 240 - STRIP, cv_px);
    ui.drawn_at = plat_ms();
}

/* ------------------------------------------------------------------- hands --- */
static void hands_to(int32_t s)
{
    if (s == ui.hand)
        return;
    if (ui.rec)
        SCENE[ui.hand]->rec(0);
    SCENE[ui.hand]->leave();
    ui.rec = 0;
    w_wreck = 0;
    ui.hand = s;
    palette_set(SCENE[s]->palette);
    lcd_fill(0, STRIP, 240, 240 - STRIP, C_BLACK);
    SCENE[s]->enter(fs_buttons(), plat_keys());
    app_say(SCENE[s]->name, "");
}

static void start(int32_t dir, int32_t way)
{
    int32_t to = (cur + dir + FL_SCENES) % FL_SCENES;
    ui.dir = dir;
    ui.queue = 0;
    w_hand = 0.0f;
    w_bars = (float)ui.bars;
    w_way = way;
    w_to = to;
    hands_to(to);
}

static void flip(int32_t dir)
{
    if (w_to < 0) {
        start(dir, 1);
        return;
    }
    if (dir == ui.dir) {
        if (w_way > 0 && w_bars < (float)ui.bars)
            ui.queue = dir;              /* it hurries already: and then the one after */
        else if (w_way > 0) {
            float left = 1.0f - along();
            w_bars = 1.0f / (left < 0.05f ? 0.05f : left);   /* what is left of it, in a bar */
        } else
            w_bars = (float)ui.bars;
        w_way = 1;
        hands_to(w_to);
    } else {                             /* back */
        ui.queue = 0;
        hands_to(cur);
        if (nxt < 0)
            w_to = -1;
        w_bars = 4.0f;
        w_way = -1;
    }
}

static void dials(void)
{
    int32_t e, k;
    for (k = 0; k < 4; k++) {
        if (!(e = plat_enc(EN_K1 + k)))
            continue;
        ui.used = ui.open = 1;
        ui.dial = k;
        if (k == 0) {
            float h;
            if (w_to < 0) {
                if (e < 0)
                    continue;
                start(ui.dir, 0);
            } else if (w_way)
                w_hand = along();
            h = w_hand + (float)e * (1.0f / 48.0f);
            w_hand = h < 0.0f ? 0.0f : h > 1.0f ? 1.0f : h;
            w_way = 0;
            hands_to(w_hand > 0.0f ? w_to : cur);
        } else if (k == 1) {
            static const uint8_t BARS[] = { 1, 2, 4, 8, 16, 32, 64 };
            int32_t i = 0;
            while (i < 6 && BARS[i] < ui.bars)
                i++;
            i += e > 0 ? 1 : -1;
            ui.bars = BARS[i < 0 ? 0 : i > 6 ? 6 : i];
            if (w_to >= 0 && w_way)
                w_bars = (float)ui.bars;
        } else if (k == 2)
            w_one = e < 0;
        else {
            float r = w_room + 0.05f * (float)e;
            w_room = r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r;
        }
    }
}

static int octaves(void)                 /* 1: the join's page has the screen and the knobs */
{
    uint32_t btn = plat_buttons() & OCTS, now = plat_ms(), hit = btn & ~ui.btn, was = ui.btn;
    ui.btn = btn;
    if (hit) {
        ui.dir = w_to < 0 ? (hit >> B_OCTUP & 1u ? 1 : -1) : ui.dir;
        ui.down_at = now;
        ui.used = 0;
        ui.dial = -1;
    }
    if (btn) {
        if (!ui.open && now - ui.down_at > 350u) {
            ui.open = ui.used = 1;
            app_say("THE JOIN", "K1 BY HAND, K2 BARS, K3 TEMPO AND KEY, K4 ROOM");
        }
        dials();
    } else if (was) {
        if (!ui.used)
            flip(was >> B_OCTUP & 1u ? 1 : -1);
        if (ui.open) {
            ui.open = 0;
            SCENE[ui.hand]->enter(fs_buttons(), plat_keys());
        }
    }
    return btn != 0;
}

static void wreck(void)                  /* REC, for the scenes that have no way of their own */
{
    int on = plat_buttons() >> B_REC & 1u;
    if (SCENE[ui.hand]->wrecks || on == ui.rec)
        return;
    ui.rec = (uint8_t)on;
    SCENE[ui.hand]->rec(on);
    w_wreck = on ? ui.hand + 1 : 0;
}

static int too_much(void)                /* the chip has been over 92 % for 0.4 s of a join. (The simulator's figure is its own computer's) */
{
#ifdef PLAT_HOST
    return 0;
#else
    static uint32_t since;
    uint32_t now = plat_ms() | 1u;
    if (nxt < 0 || plat_cpu_pct() <= 92u)
        since = 0;
    else if (!since)
        since = now;
    return since && now - since > 400u;
#endif
}

static void look(void)
{
    if (w_to < 0 && ui.queue) {
        start(ui.queue, 1);
        w_bars = 1.0f;
    }
    if (!ui.full && too_much()) {   /* two at once is more than it can do: over with it, before it crackles */
        ui.full = 1;
        w_way = w_way < 0 ? -1 : 1;
        w_bars = 0.5f;
        hands_to(w_way > 0 ? w_to : cur);
    } else if (nxt < 0)
        ui.full = 0;
}

void app_ui_init(void)
{
    int k;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.dir = 1;
    ui.bars = 8;
    ui.dial = -1;
    palette_set(SCENE[ui.hand]->palette);
    for (k = 0; k < FL_SCENES; k++)
        SCENE[k]->ui_init();             /* each as when it starts by itself */
}

void app_frame(void)
{
    ann_tick(plat_ms());
    look();
    if (octaves()) {
        if (ui.open && plat_ms() - ui.drawn_at > 60u)
            draw_join();
        plat_lights(octs(), 0, OCTS, 0, 1);
    } else {
        wreck();
        SCENE[ui.hand]->frame();
    }
    draw_strip();
}

void app_input_only(void)
{
    if (!octaves())
        SCENE[ui.hand]->input();
}

#ifdef PLAT_HOST
/* the host's expect: scene (the hands'), there (the one that sounds, alone or still), coming (-1: none), join (%), joins (done), low (whose
 * low end), bpm, pitch (0 C), clips_all; NAME:WHAT of a scene by its number ("1:tempo"); anything else of the scene in hand */
int app_expect(const char *what, int *got)
{
    int k;
    if (what[0] >= '0' && what[0] < '0' + FL_SCENES && what[1] == ':')
        return SCENE[what[0] - '0']->expect(what + 2, got);
    if (!strcmp(what, "scene"))
        *got = ui.hand;
    else if (!strcmp(what, "there"))
        *got = cur;
    else if (!strcmp(what, "coming"))
        *got = nxt;
    else if (!strcmp(what, "join"))
        *got = (int)(100.0f * along());
    else if (!strcmp(what, "joins"))
        *got = (int)joins;
    else if (!strcmp(what, "low"))
        *got = low_of;
    else if (!strcmp(what, "bpm"))
        *got = one.bpm;
    else if (!strcmp(what, "pitch"))
        *got = one.key;
    else if (!strcmp(what, "alone"))
        *got = nxt < 0 && fl_idle(&core, cur);
    else if (!strcmp(what, "clips_all")) {
        int n = (int)out_clips;
        for (k = 0; k < FL_SCENES; k++) {
            int a = 0, b = 0;
            SCENE[k]->expect("clips", &a);
            SCENE[k]->expect("bad", &b);
            n += a + b;
        }
        *got = n;
    } else
        return SCENE[ui.hand]->expect(what, got);
    return 1;
}
#endif
