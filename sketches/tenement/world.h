/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's coffee table: each scene is a place, and its four dials (dials.h) are things in it. The water rises, the thumb comes down, the
 * door opens. What plays is in it too: the kick, the dust, the voice each light or shake something. app.c includes this after its own line()
 * and ball(); the phone page has the same nine in pocket/tenement/worlds.js.
 *   world(scene, v, y0, w, h): the four dials 0..1 as heard; the picture is w x h, its top at y0 of the canvas */
#ifndef TN_WORLD_H
#define TN_WORLD_H

static const uint8_t ALSO[TN_SCENES][3] = { { 60, 150, 190 }, { 255, 70, 120 }, { 255, 206, 120 }, { 150, 110, 240 }, { 110, 130, 150 }, { 255, 90, 160 }, { 255, 120, 80 }, { 230, 150, 90 }, { 255, 150, 70 } };
static uint16_t of_scene(const uint8_t *h, float a)   /* so much of a colour over the ground, as the sound it belongs to has it (look.h) */
{
    uint8_t d[3];
    if (own_) {
        dyed(own_, h, d);
        h = d;
        a *= 0.45f + 0.55f * own_->level;
    }
    a = p_clamp(a, 0.0f, 1.0f);
    return RGB(10 + (int)(a * (float)(h[0] - 10)), 9 + (int)(a * (float)(h[1] - 9)), 13 + (int)(a * (float)(h[2] - 13)));
}
static float wv(float turns)             /* a sine, by turns; either way round */
{
    turns -= (float)(int)turns;
    if (turns < 0.0f)
        turns += 1.0f;
    return p_sin((uint32_t)(turns * 4294967040.0f));
}
static float by_chance(int a, int b)     /* 0..1, always the same for the same two */
{
    uint32_t h = ((uint32_t)a * 374761393u) ^ ((uint32_t)b * 668265263u + 1013904223u);
    h = (h ^ h >> 13) * 1274126177u;
    return (float)((h ^ h >> 16) & 4095u) * (1.0f / 4096.0f);
}
static void curve(float *was, int first, float x, float y, int w, uint16_t c)
{
    static float along;
    float dx = x - was[0], dy = y - was[1];
    along = first ? 0.0f : along + (dx < 0.0f ? -dx : dx) + (dy < 0.0f ? -dy : dy);
    if (!first && !broken(along))
        line((int32_t)was[0], (int32_t)was[1], (int32_t)x, (int32_t)y, thick(w), c);
    was[0] = x;
    was[1] = y;
}

/* SWEATBOX: the toy's own sauna full of bears (parts/k_bears.h). HEAT: the ink, the steam, and how far a kick drops them. SWEAT runs down
 * them. PIPES: how many hang there; whoever sits under the one that rings has his hand on it. DOOR: the one on the right, with a light behind it.
 * The low leans them, the dust drips, the air glints on the tiles; the metal and the voice are what rings. With the kick out the light goes, and they
 * wake one after the other, and stomp to what is left. lit: the six sounds', 0..1; out: the kick is */
#define TN_BEARS 2
#ifdef APP_WEB                           /* the phone page draws them itself, in finer points: pocket/tenement/web.c, worlds.js */
#define BR_LIST 60000
#endif
#include "k_bears.h"
#ifdef BR_LIST
static int bears_ink;                    /* RGB888 */
#endif
static void bears_see(br_see *s, const float *v, const float *lit, int out, uint32_t t)
{
    static const uint8_t HANGS[BR_KEYS] = { 7, 1, 12, 10, 4, 14, 6, 2, 9, 13, 5, 0, 11, 15, 8, 3 };   /* one after the other, spread over the wall */
    static struct { float was[2], dark; uint32_t n[2], t, backs; int out; } b;
    float dt = p_clamp((float)(int32_t)(t - b.t) * 0.001f, 0.0f, 0.1f), warm = 2.0f * v[0], c[3];
    int k, n = (int)(16.0f * v[2] + 0.5f);
    b.t = t;
    b.backs += b.out && !out;            /* the kick back: water on the stones */
    b.out = out;
    b.dark = out ? p_clamp(b.dark + 0.16f * dt, 0.0f, 1.0f) : 0.0f;
    s->kick = lit[0] * (0.55f + 0.75f * v[0]);
    s->bass = lit[1];
    s->tick = lit[5];
    s->drip = lit[2];
    s->drone = 0.1f + 0.75f * v[0];
    s->foot = out ? p_clamp(1.2f * (lit[3] > lit[4] ? lit[3] : lit[4]), 0.0f, 1.0f) : 0.0f;
    s->cut = out;
    s->heat = b.dark;
    s->lamp = lit[0];
    s->backs = b.backs;
    s->sweat = v[1];
    s->door = v[3];
    s->things = 0;
    for (k = 0; k < BR_KEYS; k++)
        s->g[k] = 0.0f;
    for (k = 0; k < n; k++)
        s->things = (uint16_t)(s->things | 1u << HANGS[k]);
    for (k = 0; k < 2; k++) {            /* a hit is another one of them each time */
        float now = lit[k ? 3 : 4], *g;
        if (now > b.was[k] + 0.12f)
            b.n[k]++;
        b.was[k] = now;
        if (!n)
            continue;
        g = &s->g[HANGS[br_hash(b.n[k], 40u + (uint32_t)k) % (uint32_t)n]];
        now *= k ? 0.6f : 1.0f;
        *g = now > *g ? now : *g;
    }
    for (k = 0; k < 3; k++) {            /* cold: hardly a colour. Boiling: nearly the stove's */
        static const uint8_t COLD[3] = { 122, 128, 146 }, HOT[3] = { 255, 74, 26 };
        c[k] = warm < 1.0f ? br_mix((float)COLD[k], (float)TN_HUE[TN_BEARS][k], warm) : br_mix((float)TN_HUE[TN_BEARS][k], (float)HOT[k], warm - 1.0f);
    }
    {
        uint8_t hot[3] = { (uint8_t)c[0], (uint8_t)c[1], (uint8_t)c[2] }, to[3];
        dyed(&looks_[KL_FLOOR], hot, to);
        s->ink = RGB(to[0], to[1], to[2]);
    }
#ifdef BR_LIST
    bears_ink = (int)c[0] << 16 | (int)c[1] << 8 | (int)c[2];
#endif
}

#ifndef BR_LIST
static void bears(const float *v, int32_t top, int32_t high)   /* high 240: the whole room, a half of the screen at a time. Else a window on it */
{
    static br_see s;
    static uint32_t t;
    float lit[6];
    int32_t rows = high < 240 ? high : 120;
    int l;
    if (top == 0) {                      /* (the second half is the same moment) */
        t = plat_ms();
        for (l = 0; l < 6; l++)
            lit[l] = is_off(l) ? 0.0f : lit_of(l);
        bears_see(&s, v, lit, is_off(KL_FLOOR), t);
        br_listen(&s, t);
    }
    cv_rect(0, 0, 240, rows, 0);
    br_draw(&s, t, rows, high < 240 ? 40 : -top);
}
#else
static void bears(const float *v, int32_t top, int32_t high) { (void)v; (void)top; (void)high; }
#endif

#define BAR(X, Y, W, H, C) cv_rect((int32_t)(X), (int32_t)(Y), (int32_t)(W) < 1 ? 1 : (int32_t)(W), (int32_t)(H) < 1 ? 1 : (int32_t)(H), C)
/* SINE WALL: the toy's own screen. Sixteen columns, a 16th each; what is struck in one lights it, as bright as it is heard and for as long.
 * The buzz is the white bars, striped with its wave; the noise is grains, a band a column; the clicks are squares at the top, the pips lines
 * across, the kick blocks at the foot, and it lifts the dark. The line over it all is the hum. BARS: how much of a column the kick, the clicks and
 * the pips light too. BEND: the line, and the stripes with it. EDGE: from soft bars to razors. GAP: what the kick eats out of the middle */
static void bars_of(const float *v, float y0, float w, float h, float kick, float t)
{
    static float glow[KL_N][16];
    static uint32_t was_ms, nz = 1;
    const uint8_t *A = TN_HUE[1], *B = ALSO[1];
    static const float FALL[KL_N] = { 6.0f, 3.0f, 7.0f, 6.0f, 4.0f, 4.0f };   /* a second */
    uint32_t now = plat_ms(), z;
    float dt = p_clamp((float)(int32_t)(now - was_ms) * 0.001f, 0.0f, 0.2f), each = w * (1.0f / 16.0f), mid = y0 + 0.5f * h, hole, g, x, y, wide, bent = p_clamp(2.0f * v[1] - 1.0f, 0.0f, 1.0f), was[2];
    int at = k_band_step(&core.b), i, k, l, n;
    if (dt > 0.0f) {                     /* (the lower half of a full screen is the same moment) */
        was_ms = now;
        for (l = 0; l < KL_N; l++) {
            for (i = 0; i < 16; i++)
                glow[l][i] = p_tidy(glow[l][i] * (1.0f - p_clamp(FALL[l] * dt, 0.0f, 1.0f)));
            g = is_off(l) ? 0.0f : lit_of(l);
            glow[l][at] = g > glow[l][at] ? g : glow[l][at];
        }
    }
    hole = 0.46f * h * v[3] * v[3] * (0.12f + 0.88f * kick);
    BAR(0, y0, w, h, of_scene(A, 0.13f * kick));
    for (i = 0; i < 16; i++) {
        x = each * (float)i;
        whose(KL_AIR);
        BAR(x, y0, 1, h, of_scene(A, 0.09f + 0.13f * kick));
        if ((g = glow[KL_AIR][i]) > 0.03f) {   /* the noise */
            y = y0 + h * (float)i * (1.0f / 16.0f);
            n = (int)(w * h * (1.0f / 16.0f) * 0.14f * p_clamp(g, 0.0f, 1.0f));
            for (k = 0; k < n; k++) {
                float down;
                z = nz = nz * 1664525u + 1013904223u;
                down = y + (float)(z & 0xFFFFu) * h * (1.0f / 1048576.0f);
                if (down < mid - hole || down > mid + hole)
                    BAR((float)(z >> 16) * w * (1.0f / 65536.0f), down, 2, 1, of_scene(A, 0.35f + 0.65f * g));
            }
        }
        whose(KL_METAL);
        g = glow[KL_METAL][i];           /* the bars. The others lend them light */
        for (l = 0; l < 3; l++) {
            static const uint8_t LENDS[3] = { KL_FLOOR, KL_DUST, KL_VOICE };
            float a = 1.2f * v[0] * glow[LENDS[l]][i];
            g = a > g ? a : g;
        }
        if (g > 0.03f) {
            float hard = 0.6f + 5.0f * v[2] * v[2];
            g = p_clamp(g, 0.0f, 1.0f);
            wide = each * (0.92f - 0.42f * v[2]);
            for (k = 0; k < (int)h; k += 2) {
                float s = p_clamp(0.5f + hard * 0.5f * wv(0.043f * (float)k) * wv(0.0159f * (float)k), 0.0f, 1.0f);
                y = y0 + (float)k;
                if (y > mid - hole && y < mid + hole)
                    continue;
                BAR(x + 1.0f + 0.9f * each * bent * wv(0.011f * (float)k + 0.4f * t), y, wide, 2, of_scene(A, g * (s + (1.0f - s) * g * g)));
            }
        }
        whose(KL_DUST);
        if ((g = glow[KL_DUST][i]) > 0.05f)
            BAR(x + 0.25f * each, y0 + 0.05f * h, 0.5f * each, 5, of_scene(A, 0.3f + g));
        whose(KL_VOICE);
        if ((g = glow[KL_VOICE][i]) > 0.05f)
            BAR(0, y0 + h * (0.14f + 0.011f * (float)i), w, 1, of_scene(B, 0.2f + g));
        whose(KL_FLOOR);
        if ((g = glow[KL_FLOOR][i]) > 0.25f)
            BAR(x, y0 + h - 14.0f, each - 1.0f, 8, of_scene(A, g));
    }
    whose(KL_LOW);
    g = lit_of(KL_LOW);                  /* the hum */
    for (i = 0; i <= 60; i++) {
        float u = (float)i * (1.0f / 60.0f);
        y = mid + h * (0.05f + 0.3f * v[1]) * wv(u * (1.0f + bent + v[1]) + 0.05f * t);
        curve(was, i == 0, u * w, y, g > 0.8f ? 2 : 1, of_scene(B, 0.45f + 0.5f * g));
    }
}

/* DEPARTURES: a row of the board (board.h says what is on it), its cards turning over when the name does. y: its top; tall: 19 or 40 */
static void board_row(int l, int32_t y, int32_t tall, int32_t wide, int picked)
{
    static struct { const char *is; uint32_t at; } was[KL_N];
    const char *s = board_name(l), *q;
    const felucca_font_t *f = tall > 30 ? &FONT_M : &FONT_B;
    int32_t cw = tall > 30 ? 16 : 11, ch = tall > 30 ? 25 : 17, x0 = 9, x;
    int i, n = 0, hit = 0, at = board_letter(l, &hit), gone, plain;
    float here = board_here(l), near = 0.38f + 0.62f * core.near[l], lit = lit_of(l);
    const k_cut *k = &K_CUT[tn_heard(&core, l)->cut];
    char t[24];
    if (was[l].is != s) {
        was[l].is = s;
        was[l].at = plat_ms();
    }
    while (n < BOARD_CELLS && s[n])
        n++;
    if (picked)
        cv_rect(0, y, wide, tall - 1, RGB(58, 52, 70));
    cv_rect(2, y + 1, 4, ch - 1, ink(k, picked ? 100 : 25 + (int)(75.0f * lit)));
    plain = is_shut(l);
    for (i = 0; i < BOARD_CELLS; i++) {
        char c[2] = { i < n ? s[i] : ' ', 0 };
        int turning = since(was[l].at) < 90 + 45 * i, on = at == i && !plain;
        x = x0 + cw * i;
        gone = (float)i >= here * (float)n - 0.01f;
        if (turning || (i < n && !gone && here < 0.99f && (float)i > here * (float)n - 1.6f))
            c[0] = (char)('A' + (int)(25.9f * by_chance(i + 16 * l, (int)(plat_ms() / 55u))));
        else if (gone)
            c[0] = ' ';
        on = on && c[0] != ' ';
        cv_rect(x, y + 1, cw - 1, ch - 1, on && hit ? ink(k, 45 + (int)(55.0f * lit)) : on ? RGB(66, 60, 66) : RGB(27, 25, 29));
        if (c[0] != ' ')
            cv_text(x + (cw - 1 - text_w(f, c)) / 2, y + (tall > 30 ? 1 : 1), f, c, on && hit ? RGB(12, 11, 14) : plain ? RIM : of_scene(TN_HUE[TN_STATION], near));
        cv_rect(x, y + ch / 2 + 1, cw - 1, 1, RGB(15, 14, 17));   /* where the card is hinged */
    }
    q = board_says(t, l);
    x = tall > 30 ? x0 : wide - 4 - text_w(&FONT_T, q);
    cv_text(x, tall > 30 ? y + 26 : y + 3, &FONT_T, q, q[0] == 'O' && q[1] == 'N' ? RGB(150, 190, 120) : q[0] == 'L' && q[1] == 'E' ? RED : l ? WARN : SAND);
}

static void world(int scene, const float *v, int32_t top, int32_t wide, int32_t high)
{
    const uint8_t *A = TN_HUE[scene], *B = ALSO[scene];
    float w = (float)wide, h = (float)high, y0 = (float)top, t = (float)(plat_ms() & 0x3FFFFFu) * 0.001f, kick = lit_of(KL_FLOOR), low = lit_of(KL_LOW),
          dust = lit_of(KL_DUST), voice = lit_of(KL_VOICE), metal = lit_of(KL_METAL), air = lit_of(KL_AIR), x, y, r, a, was[2] = { 0.0f, 0.0f };
    int i, k, n;
    if (scene == TN_BEARS) {             /* SWEATBOX: a sauna, and who is in it */
        bears(v, top, high);
        return;
    }
    whose(-1);
    switch (scene) {
    case 0: {                            /* TIDE: where the water stands. DRIPS fall in it, PULL drags it about, FOG lies on it */
        float sea = y0 + h * (0.9f - 0.68f * v[0]);
        r = h * (0.17f + 0.02f * air);
        whose(KL_VOICE);
        ball((int32_t)(w * 0.68f), (int32_t)(y0 + h * 0.3f), (int32_t)r, of_scene(A, (1.0f - 0.75f * v[3]) * (0.75f + 0.25f * voice)));
        whose(KL_LOW);
        BAR(0, sea, w, y0 + h - sea, of_scene(B, 0.1f));
        for (k = 0, y = sea; y < y0 + h; k++, y += 7.0f + 0.4f * (float)k)
            for (i = 0; i < 12; i++) {
                a = wv(0.13f * (float)k + 0.09f * (float)i + t * (0.05f + 0.16f * v[2]));
                x = w * ((float)i + 0.5f * (float)(k & 1)) / 12.0f + 22.0f * v[2] * (wv(0.07f * (float)k - t * 0.11f) + kick * (0.5f - (float)i / 12.0f) * 2.0f);
                n = x > w * 0.68f - r && x < w * 0.68f + r;
                whose(n ? KL_VOICE : KL_LOW);
                if (!broken(x + 5.0f * (float)k))
                    BAR(x, y + 2.0f * a, 6.0f + 7.0f * (a + 1.0f), thick(2), of_scene(n ? A : B, 0.3f + 0.35f * a * a + 0.35f * (n ? voice : low)));
            }
        whose(KL_DUST);
        n = 1 + (int)(9.0f * v[1]);
        for (i = 0; i < n; i++) {
            a = t * (0.35f + 0.25f * by_chance(i, 3)) + by_chance(i, 1);
            k = (int)a;
            a -= (float)k;
            x = w * (0.06f + 0.88f * by_chance(i, k));
            if (a < 0.6f)
                BAR(x, y0 + (sea - y0) * a * a * 2.78f, 2, 7, of_scene(A, 0.9f));
            else {
                r = 34.0f * (a - 0.6f) * 2.5f;
                for (k = 0; k < 10; k++)
                    BAR(x + r * wv(0.1f * (float)k), sea + 5.0f + 0.3f * r * wv(0.1f * (float)k + 0.25f), 3, 1, of_scene(A, 1.0f - (a - 0.6f) * 2.5f));
            }
        }
        whose(KL_AIR);
        for (k = 0; k < (int)(13.0f * v[3]); k++) {
            y = y0 + h * (0.12f + 0.06f * (float)k);
            for (i = 0; i < 15; i++)
                BAR(w * (float)i / 15.0f + 9.0f * wv(0.17f * (float)k + t * 0.03f), y, 9 + (k * 5 + i * 3) % 7, 2, of_scene(A, 0.2f + 0.18f * v[3]));
        }
        break;
    }
    case 1:                              /* sixteen columns, a 16th each */
        bars_of(v, y0, w, h, kick, t);
        break;
    case 3: {                            /* a record: the THUMB on it, FLUFF, how WARPed it is, and a GROOVE that slips */
        float cx = w * 0.5f, cy = y0 + h * 0.52f, big_ = h * (w > 1.6f * h ? 0.9f : 0.5f), turn = t * (0.55f - 0.42f * v[0]);
        for (k = 0; k < 8; k++) {
            whose(k > 5 ? KL_FLOOR : k & 1 ? KL_LOW : KL_VOICE);
            r = big_ * (1.0f - 0.1f * (float)k);
            for (i = 0; i <= 32; i++) {
                float u = (float)i / 32.0f, s = wv(u), c = wv(u + 0.25f), away = u > 0.5f ? 1.0f - u : u;
                a = r * (1.0f + 0.09f * v[3] * wv(5.0f * u + turn + 0.13f * (float)k) * (k & 1 ? 1.0f : -1.0f)) * (1.0f - (0.06f + 0.3f * v[0]) * p_exp2(-90.0f * away * away));
                x = cx + a * c;
                y = cy + a * s * 0.5f + h * 0.17f * v[2] * wv(u + turn);
                curve(was, i == 0, x, y, k == (int)(core.b.step & 7u) && low > 0.2f ? 2 : 1, of_scene(k > 5 ? B : A, 0.24f + 0.09f * (float)(k & 1) + 0.6f * (k == (int)(core.b.step & 7u) ? voice : 0.25f * kick)));
            }
        }
        whose(KL_DUST);
        for (i = 0; i < (int)(90.0f * v[1]); i++) {
            a = by_chance(i, 1) + turn;
            r = big_ * (0.25f + 0.75f * by_chance(i, 2));
            BAR(cx + r * wv(a + 0.25f), cy + 0.5f * r * wv(a) + h * 0.17f * v[2] * wv(a + turn), 1.0f + 2.0f * dust, 1.0f + 2.0f * dust, of_scene(B, 0.6f + 0.4f * dust));
        }
        whose(KL_FLOOR);
        ball((int32_t)cx, (int32_t)cy, 3 + (int32_t)(5.0f * kick), of_scene(A, 1.0f));
        r = h * (0.08f + 0.07f * v[0]);
        x = cx + big_ * (0.98f - 0.3f * v[0]);
        y = cy - h * 0.5f * (1.0f - v[0]) + h * 0.17f * v[2] * wv(turn);
        for (i = 0; i < 9; i++)
            ball((int32_t)(x + (float)i * 6.0f), (int32_t)(y - (float)i * 5.0f), (int32_t)r, of_scene(A, i ? 0.42f : 0.62f + 0.3f * kick));
        ball((int32_t)(x + 3.0f), (int32_t)(y - 2.0f), (int32_t)(r * 0.6f), of_scene(A, 0.95f));
        break;
    }
    case 4: {                            /* a corridor: WEIGHT on the ceiling, SLABS along it, a HATCH at its end, and how long the HALL is */
        float cx = w * (0.5f + 0.03f * wv(t * 0.05f)), cy = y0 + h * (0.5f + 0.16f * v[0]), end = 0.34f - 0.29f * v[3], roof;
        n = 2 + (int)(9.0f * v[1] + 0.5f);
        for (k = 0; k < n; k++) {
            whose(k & 1 ? KL_LOW : KL_METAL);
            a = (float)k / (float)n;
            r = 1.0f + (end - 1.0f) * (1.0f - (1.0f - a) * (1.0f - a));
            roof = 0.5f * h * r * (1.0f - 0.55f * v[0]) * (1.0f - 0.12f * kick);
            a = 0.8f - 0.62f * a + 0.5f * (k == (int)(core.b.step % (uint32_t)n) ? metal : 0.0f);
            i = 2 + (int)(9.0f * r);
            BAR(cx - 0.5f * w * r, cy - roof, w * r, (float)i * (1.0f + 1.6f * v[0]), of_scene(k & 1 ? B : A, a * (0.45f + 0.4f * kick)));   /* the lintel */
            BAR(cx - 0.5f * w * r, cy - roof, i, roof + 0.5f * h * r, of_scene(k & 1 ? B : A, a * 0.55f));
            BAR(cx + 0.5f * w * r - (float)i, cy - roof, i, roof + 0.5f * h * r, of_scene(k & 1 ? B : A, a * 0.7f));
        }
        for (k = 0; k < 4; k++)
            line((int32_t)(k & 1 ? w - 1.0f : 0.0f), (int32_t)(k & 2 ? y0 + h - 1.0f : cy - 0.5f * h * (1.0f - 0.55f * v[0])), (int32_t)(cx + (k & 1 ? 0.5f : -0.5f) * w * end), (int32_t)(cy + (k & 2 ? 0.5f : -0.5f + 0.27f * v[0]) * h * end), 1, of_scene(B, 0.5f));
        whose(KL_VOICE);
        r = 0.42f * end;
        BAR(cx - w * r, cy - h * r * 0.8f, 2.0f * w * r, 1.8f * h * r, of_scene(A, 0.12f));
        BAR(cx - w * r * v[2], cy - h * r * 0.8f, 2.0f * w * r * v[2], 1.8f * h * r, of_scene(A, 0.6f + 0.4f * voice));
        for (i = 0; i < (int)(7.0f * v[2]); i++)    /* what comes in through it */
            BAR(cx - w * (r + 0.05f * (float)i), y0 + h - 3.0f - 4.0f * (float)(6 - i), 2.0f * w * (r + 0.05f * (float)i), 2, of_scene(A, 0.5f - 0.05f * (float)i));
        break;
    }
    case 5: {                            /* a heap of BLOCKS that LIMPs, stretches like RUBBER, and SULKs */
        static const uint8_t LANE_OF[5] = { KL_LOW, KL_VOICE, KL_DUST, KL_METAL, KL_AIR };
        float foot = y0 + h * 0.96f, limp = core.b.step & 4u ? 1.0f : -1.0f, size = h * 0.2f;
        n = 2 + (int)(13.0f * v[1] + 0.5f);
        for (k = n - 1; k >= 0; k--) {
            int col = k < 5 ? k : k < 9 ? k - 5 : k < 12 ? k - 9 : k < 14 ? k - 12 : 0, row = k < 5 ? 0 : k < 9 ? 1 : k < 12 ? 2 : k < 14 ? 3 : 4, many = 5 - row;
            float hit = lit_of(LANE_OF[(col + 2 * row) % 5]), tall = size * (1.0f + (0.1f + 0.9f * v[2]) * hit) * (1.0f - 0.35f * v[3]), broad = w / 6.4f * (1.0f - 0.25f * v[2] * hit + 0.18f * v[3]);
            float lean = (v[0] * 0.7f * (0.5f + 0.5f * kick) * limp + 0.12f * v[3]) * (float)(row + 1);
            if (n < 5)
                many = n;
            x = w * 0.5f + ((float)col - 0.5f * (float)(many - 1)) * w / 5.6f;
            y = foot - (float)row * size * (1.0f - 0.35f * v[3]);
            whose(LANE_OF[(col + 2 * row) % 5]);
            for (i = 0; i < 8; i++)      /* leaning: slice by slice */
                if (!broken(2.0f * (float)i))
                    BAR(x - 0.5f * broad + lean * 6.0f * ((float)i + 1.0f) / 8.0f + lean * 5.0f * (float)row, y - tall * ((float)i + 1.0f) / 8.0f, broad, tall / 8.0f + 1.0f,
                    of_scene((k * 7) % 3 ? A : B, (0.24f + 0.03f * (float)i + 0.6f * hit) * (1.0f - 0.45f * v[3])));
            BAR(x - 0.5f * broad + lean * 6.0f + lean * 5.0f * (float)row, y - tall, broad, thick(2), of_scene(A, 0.95f - 0.4f * v[3]));
        }
        whose(KL_AIR);
        whose(KL_AIR);
        for (i = 0; i < (int)(10.0f * v[3]); i++)   /* its own weather */
            BAR(w * 0.2f + w * 0.6f * by_chance(i, 1), y0 + h * 0.08f + (float)((int)(t * 40.0f + 90.0f * by_chance(i, 2)) % (int)(h * 0.4f)), 1, 6, of_scene(B, 0.6f));
        break;
    }
    case 6: {                            /* a SWARM round a light, the last of the DUSK, a drum's SKIN, and how far AWAY it all is */
        float near_ = 1.0f - 0.72f * v[3], land = y0 + h * (0.62f + 0.12f * v[3]);
        for (k = 0; k < 9; k++) {
            a = (1.0f - v[1]) * (0.12f + 0.085f * (float)k);
            BAR(0, y0 + (land - y0) * (float)k / 9.0f, w, (land - y0) / 9.0f + 1.0f, of_scene(k > 5 ? B : A, 0.55f * a));
        }
        whose(KL_AIR);
        for (i = 0; i < 26; i++)
            if (by_chance(i, 8) < v[1])
                BAR(w * by_chance(i, 1), y0 + (land - y0) * by_chance(i, 2), 1 + (i & 1), 1 + (i & 1), of_scene(A, 0.35f + 0.5f * by_chance(i, (int)(t * 2.0f))));
        whose(KL_LOW);
        BAR(0, land, w, y0 + h - land, of_scene(A, 0.07f));
        for (i = 0; i < 20; i++) {       /* the trees over there */
            a = h * 0.34f * near_ * (0.4f + 0.6f * by_chance(i, 5));
            BAR(w * (float)i / 20.0f, land - a, w / 20.0f - 1.0f, a, of_scene(A, 0.02f + 0.05f * v[3]));
        }
        whose(KL_VOICE);
        for (k = 0; k < 5; k++) {        /* the skin: rings that the voice sends out */
            r = w * 0.42f * near_ * ((float)k + 1.0f) / 5.0f;
            for (i = 0; i <= 20; i++) {
                float u = (float)i / 20.0f;
                curve(was, i == 0, w * 0.36f + r * wv(u + 0.25f), land + (y0 + h - land) * 0.55f + 0.26f * r * wv(u) + (1.0f + 8.0f * v[2]) * (0.25f + voice) * wv(0.24f * (float)k - t * 1.7f) * near_, 1, of_scene(k & 1 ? B : A, 0.25f + 0.35f * v[2] + 0.4f * voice));
            }
        }
        x = w * 0.7f;
        y = y0 + h * 0.34f;
        whose(KL_FLOOR);
        ball((int32_t)x, (int32_t)y, (int32_t)(h * 0.09f * near_ + 2.0f + 2.0f * kick), of_scene(B, 0.9f));
        whose(KL_DUST);
        n = 3 + (int)(75.0f * v[0]);
        for (i = 0; i < n; i++) {
            float speed = 0.2f + 0.5f * by_chance(i, 3);
            r = h * near_ * (0.14f + 0.55f * by_chance(i, 4)) * (1.0f + 0.5f * dust * by_chance(i, 6));
            BAR(x + 1.5f * r * wv(t * speed + by_chance(i, 1)), y + 0.7f * r * wv(t * speed * 1.37f + by_chance(i, 2)), 1.0f + 2.2f * near_ * (0.4f + dust), 1.0f + 2.2f * near_ * (0.4f + dust), of_scene(A, 0.6f + 0.4f * dust));
        }
        break;
    }
    case TN_STATION:                     /* the board itself: TRAFFIC, DELAYS, PLATFORM and TANNOY are all to be read on it */
        for (i = 0; i < KL_N; i++)
            board_row(i, top + high * i / KL_N, high > 200 ? 40 : 19, wide, 0);
        break;
    default: {                           /* looking down the stairwell: how far it DROPs, the LEAK into it, STEAM coming up, and the earth that BURYs it */
        float cx = w * 0.5f, cy = y0 + h * 0.54f, deep = 0.75f - 0.17f * v[2];
        n = 3 + (int)(9.0f * v[2]);
        for (k = 0, r = 1.0f; k < n; k++, r *= deep) {
            float hx = 0.5f * w * r, hy = 0.5f * h * r, tw = 0.08f * v[2] * (float)k * wv(t * 0.06f);
            float px[4] = { -hx, hx, hx, -hx }, py[4] = { -hy, -hy, hy, hy };
            whose(k % KL_N);
            a = 0.75f - 0.55f * (float)k / (float)n + 0.5f * (k == (int)(core.b.step % (uint32_t)n) ? kick : 0.0f);
            for (i = 0; i < 4; i++) {
                float qx = px[(i + 1) & 3], qy = py[(i + 1) & 3];
                int j;
                curve(was, 1, cx + px[i] - tw * py[i], cy + py[i] + tw * px[i], 1, 0);   /* (each side counts from its own corner) */
                for (j = 1; j <= 10; j++)   /* (in tenths, so that it can be broken) */
                    curve(was, 0, cx + px[i] + (qx - px[i]) * 0.1f * (float)j - tw * (py[i] + (qy - py[i]) * 0.1f * (float)j), cy + py[i] + (qy - py[i]) * 0.1f * (float)j + tw * (px[i] + (qx - px[i]) * 0.1f * (float)j), 1, of_scene(k & 1 ? B : A, a));
                for (j = 1; j < 5; j++) {        /* its tiles, as far as the next landing */
                    float mx = px[i] + (qx - px[i]) * (float)j / 5.0f, my = py[i] + (qy - py[i]) * (float)j / 5.0f;
                    if (k < 4)
                        line((int32_t)(cx + mx - tw * my), (int32_t)(cy + my + tw * mx), (int32_t)(cx + deep * (mx - tw * my)), (int32_t)(cy + deep * (my + tw * mx)), 1, of_scene(A, 0.4f * a + 0.3f * metal));
                }
            }
        }
        whose(KL_LOW);
        ball((int32_t)cx, (int32_t)cy, 2 + (int32_t)(6.0f * low), of_scene(B, 0.5f + 0.5f * low));
        whose(KL_VOICE);
        for (i = 0; i < 1 + (int)(15.0f * v[1]); i++) {   /* drops, away from you and down */
            a = t * (0.45f + 0.3f * by_chance(i, 3)) + by_chance(i, 4);
            k = (int)a;
            a -= (float)k;
            r = 1.0f - a;
            x = by_chance(i, k) - 0.5f;
            BAR(cx + w * x * r * r, cy - 0.5f * h * r * r, 1.0f + 4.0f * r, 2.0f + 8.0f * r, of_scene(A, 0.5f + 0.5f * voice));
        }
        whose(KL_AIR);
        for (i = 0; i < (int)(46.0f * v[0]); i++) {
            a = t * (0.07f + 0.1f * by_chance(i, 7)) + by_chance(i, 8);
            k = (int)a;
            a -= (float)k;
            r = 3.0f + 15.0f * a;
            BAR(w * by_chance(i, k) + 12.0f * wv(a + by_chance(i, 9)) - r, y0 + h * (1.0f - a), 2.0f * r, 2, of_scene(A, (0.5f + 0.4f * air) * (1.0f - a)));
        }
        whose(KL_LOW);
        n = (int)(9.0f * v[3] + 0.4f);   /* the earth, cut through: its beds are lines, sagging where the shaft is hollow */
        for (k = 1; k <= n; k++) {
            r = h * 0.56f * v[3] * (float)k / (float)n;
            for (i = 0; i <= 24; i++) {
                float d = (float)(i - 12) / 12.0f;
                y = y0 + r + (1.5f + 0.5f * (float)k) * (wv(0.45f * d + 0.06f * (float)k) + 0.45f * wv(1.15f * d - 0.03f * (float)k)) + 0.16f * r * (1.0f - d * d) * (1.0f + 0.5f * kick);
                if (k == n || k % 3 != 2 || i & 1)
                    curve(was, i == 0, w * (float)i / 24.0f, y, 1, of_scene(k == n || k % 3 == 0 ? B : A, k == n ? 0.8f + 0.2f * kick : 0.2f + 0.03f * (float)k + (k % 3 == 0 ? 0.3f * low : 0.0f)));
                if (k % 3 == 1 && k < n && by_chance(i, k) < 0.6f)   /* and its stones */
                    BAR(w * ((float)i + by_chance(k, i)) / 24.0f, y - 3.0f - 0.2f * r / (float)k, 3.0f + 3.0f * by_chance(i, k + 5), 2, of_scene(A, 0.3f));
            }
        }
        break;
    }
    }
    whose(-1);
#undef BAR
}
#endif
