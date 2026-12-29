/* SPDX-License-Identifier: MPL-2.0 */
/* The coffee table's other pictures: lf1m's own, from the SVG generator EP0CH, as the phone page has them (pocket/tenement/shapes.js), with as much
 * left out as a screen of 240 pixels wants. The same four dials bend them and the same six sounds move them. app.c includes this after world.h.
 *   shape_of(scene, v, top, w, h): as world(). SHAPED[scene]: its name, or 0 where there is none (SWEATBOX keeps its bears)
 * Everything is flat rectangles, a row or a cell at a time: rings and faces are filled as rows, which costs less than lines of dots. */
#ifndef TN_SHAPES_H
#define TN_SHAPES_H

static const char *const SHAPED[TN_SCENES] = { "36 / AMBER TIDE", "08 / MOIRE", 0, "47 / SIDE A", "43 / THE CANOPY", "45 / VEGA", "35 / VIOLET SKYLINE", "46 / PHOSPHOR TUNNEL" };

#define BAR(X, Y, W, H, C) cv_rect((int32_t)(X), (int32_t)(Y), (int32_t)(W) < 1 ? 1 : (int32_t)(W), (int32_t)(H) < 1 ? 1 : (int32_t)(H), C)
static struct { uint32_t ms; float t, sway, spin, flow, turn, beam, leak; int rows; } go_;   /* what goes on by itself: added up, so a dial changes its speed and never its place */
static float mixf(float a, float b, float w) { return a + (b - a) * w; }
static float above0(float x) { return x > 0.0f ? x : 0.0f; }

/* a ring round cx, cy, a row at a time; flat: how low it lies, slant: how far it leans; wob: its radius swings, n times round */
static void hoop(float cx, float cy, float r, float flat, float slant, float wob, float at, uint16_t c)
{
    float ry = r * flat, y;
    int32_t j = (int32_t)(cy - ry), end = (int32_t)(cy + ry);
    if (r < 1.0f)
        return;
    j = j < 0 ? 0 : j;
    end = end > go_.rows ? go_.rows : end;
    for (; j <= end; j += 2) {
        float d, x1, x0, a;
        if (broken((float)j - cy))        /* (from its middle: the screen is drawn in two halves) */
            continue;
        y = ((float)j - cy) / flat;
        d = y < 0.0f ? -y : y;
        x1 = p_sqrt(above0(r * r - d * d));
        a = d + 2.0f / flat;
        x0 = p_sqrt(above0(r * r - a * a));
        a = slant * y;
        if (wob > 0.0f)
            a += wob * wv(0.031f * y + at);
        BAR(cx + x0 + a, j, x1 - x0 + 1.0f, thick(1), c);
        BAR(cx - x1 + a, j, x1 - x0 + 1.0f, thick(1), c);
    }
}
static void plate(float cx, float cy, float r, float flat, float slant, uint16_t c)   /* the same, filled */
{
    int32_t j = (int32_t)(cy - r * flat), end = (int32_t)(cy + r * flat);
    j = j < 0 ? 0 : j;
    end = end > go_.rows ? go_.rows : end;
    for (; j <= end; j++) {
        float y = ((float)j - cy) / flat, x = p_sqrt(above0(r * r - y * y));
        BAR(cx - x + slant * y, j, 2.0f * x + 1.0f, 1, c);
    }
}
static void face(const float *p, uint16_t c)   /* four corners, no dents: filled */
{
    float lo = p[1], hi = p[1], y, x, l, r;
    int32_t j, end;
    int i;
    for (i = 1; i < 4; i++) {
        lo = p[2 * i + 1] < lo ? p[2 * i + 1] : lo;
        hi = p[2 * i + 1] > hi ? p[2 * i + 1] : hi;
    }
    if (hi < 0.0f || lo > (float)go_.rows)
        return;
    j = lo < 0.0f ? 0 : (int32_t)lo;
    end = hi > (float)go_.rows ? go_.rows : (int32_t)hi;
    for (; j <= end; j++) {
        y = p_clamp((float)j + 0.5f, lo, hi);
        l = 9999.0f;
        r = -9999.0f;
        for (i = 0; i < 4; i++) {
            const float *a = p + 2 * i, *b = p + 2 * ((i + 1) & 3);
            if ((a[1] <= y) == (b[1] <= y))
                continue;
            x = a[0] + (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]);
            l = x < l ? x : l;
            r = x > r ? x : r;
        }
        if (r >= l)
            BAR(l, j, r - l + 1.5f, 1, c);
    }
}

static void shape_of(int scene, const float *v, int32_t top, int32_t wide, int32_t high)
{
    float w = (float)wide, h = (float)high, y0 = (float)top, kick = lit_of(KL_FLOOR), low = lit_of(KL_LOW), dust = lit_of(KL_DUST),
          voice = lit_of(KL_VOICE), metal = lit_of(KL_METAL), air = lit_of(KL_AIR), x, y, r, a, t, was[2] = { 0.0f, 0.0f };
    int step = (int)(core.b.step & 15u), i, k, n;
    if (top == 0) {                      /* (the lower half of a full screen is the same moment) */
        uint32_t now = plat_ms();
        float dt = p_clamp((float)(int32_t)(now - go_.ms) * 0.001f, 0.0f, 0.2f);
        go_.ms = now;
        go_.t = (float)(now & 0x3FFFFFu) * 0.001f;
        go_.sway += dt * (0.02f + 0.22f * v[2]);
        go_.spin += dt * 0.4f * (1.0f - 0.88f * v[0]);
        go_.flow += dt * (0.35f + 0.7f * low);
        go_.turn += dt * (0.01f + 0.03f * v[1]);
        go_.beam += dt * (0.06f + 0.08f * low);
        go_.leak += dt * (0.5f + voice);
        if (go_.flow >= 2.0f)
            go_.flow -= 2.0f;
    }
    go_.rows = high < 240 ? (int)high : 120;
    t = go_.t;
    whose(-1);
    switch (scene) {
    case 0: {                            /* 36 / AMBER TIDE: TIDE, DRIPS, PULL, FOG */
        static const uint8_t YEL[3] = { 255, 255, 85 }, RED_[3] = { 255, 85, 85 }, BRN[3] = { 170, 85, 0 }, WHT[3] = { 255, 255, 255 };
        float sea = y0 + (float)((int)(h * (0.93f - 0.8f * v[0]) / 4.0f) * 4), mx = w * 0.62f, my = y0 + h * 0.3f, mr = h * 0.17f * (1.0f + 0.08f * kick);
        whose(KL_AIR);
        for (i = 0; i < 26; i++)         /* the stars */
            if ((y = y0 + h * 0.6f * by_chance(i, 2)) < sea - 4.0f)
                BAR(w * by_chance(i, 1), y, 2, 2, of_scene(WHT, 0.28f * (1.0f - 0.8f * v[3]) + (by_chance(i, (int)(t * 5.0f)) < dust ? 0.6f : 0.0f)));
        whose(KL_VOICE);
        for (k = 0; k < (int)(2.0f * mr / 4.0f); k++) {   /* the moon, in half blocks */
            a = ((float)k + 0.5f) * 4.0f - mr;
            n = (int)(p_sqrt(above0(mr * mr - a * a)) / 5.0f) * 5;
            if (my + a < sea) {
                BAR(mx - (float)n - 5.0f - 5.0f * voice, my + a, 2 * n + 10 + (int)(10.0f * voice), 1, of_scene(BRN, 0.6f + 0.4f * voice));
                BAR(mx - (float)n, my + a - 2.0f, 2 * n, 4, of_scene(RED_, 1.0f - 0.35f * v[3]));
            }
        }
        whose(KL_METAL);
        BAR(0, sea, w, 1.0f + 2.0f * metal, of_scene(BRN, 1.0f));
        for (k = 0; (y = sea + 7.0f + 9.0f * (float)k) < y0 + h + 6.0f; k++) {   /* the swells */
            float up = (1.0f + 7.0f * v[2]) * (1.0f + 0.05f * (float)k) + 4.0f * low, way = k & 1 ? 1.0f : -1.0f, on = k & 1 ? 0.45f + 0.5f * kick : 0.65f + 0.35f * low;
            if (y < -12.0f || y > (float)go_.rows + 12.0f)
                continue;
            for (i = 0; i < 48; i++) {
                x = 5.0f * (float)i;
                a = (float)((int)((y + up * wv((0.03f + 0.007f * (float)(k % 7)) * (float)i + by_chance(k, 11) + way * (go_.sway + 0.25f * v[2] * kick)) + 64.0f) / 4.0f) * 4 - 64);
                n = x > mx - mr * 0.75f - 1.6f * (float)k && x < mx + mr * 0.75f + 1.6f * (float)k;
                whose(n ? KL_VOICE : k & 1 ? KL_LOW : KL_METAL);
                if (a >= sea && !broken(x + 7.0f * (float)k))
                    BAR(x, a, 5, 3, n ? of_scene(WHT, 0.4f + 0.4f * voice) : of_scene(k & 1 ? YEL : BRN, on));
            }
        }
        whose(KL_DUST);
        n = 1 + (int)(26.0f * v[1]);
        for (i = 0; i < n; i++) {        /* the rain */
            a = t * (0.4f + 0.35f * by_chance(i, 3)) + by_chance(i, 1);
            k = (int)a;
            a = (a - (float)k) * 1.25f;
            x = (float)((int)(by_chance(i, k) * 48.0f) * 5 + 2);
            r = sea + (y0 + h - sea) * 0.6f * by_chance(i, k + 7);
            if (a < 1.0f) {
                y = y0 + (r - y0) * a;
                BAR(x, y - 14.0f, 1, 10, of_scene(RED_, 0.55f));
                BAR(x, y - 4.0f, 2, 5, of_scene(WHT, 1.0f));
            } else {
                BAR(x - 60.0f * (a - 1.0f) - 4.0f, r, 5, 1, of_scene(WHT, 1.0f - 3.6f * (a - 1.0f)));
                BAR(x + 60.0f * (a - 1.0f), r, 5, 1, of_scene(WHT, 1.0f - 3.6f * (a - 1.0f)));
            }
        }
        whose(KL_AIR);
        if (v[3] > 0.03f)
            for (k = -9; k <= 9; k++) {  /* the fog, thickest at the water: a dither */
                a = v[3] * 1.35f * (1.0f - (float)(k < 0 ? -k : k) / (1.0f + 9.0f * v[3]));
                y = sea + 6.0f * (float)k;
                if (a < 0.05f || y < y0 || y < -4.0f || y > (float)go_.rows)
                    continue;
                for (i = 0; i < 40; i++)
                    if (0.5f + 0.5f * wv(0.045f * (float)i + 0.11f * (float)k + t * (0.03f + 0.05f * air)) < a)
                        BAR(6 * i + 3 * (k & 1), y, 3, 3, of_scene(BRN, 0.35f + 0.4f * v[3]));
            }
        break;
    }
    case 1: {                            /* 08 / MOIRE: BARS, BEND, EDGE, GAP */
        static const uint8_t PNK[3] = { 255, 79, 163 }, TEA[3] = { 57, 213, 208 }, VIO[3] = { 138, 108, 255 };
        float gap = 26.0f - 18.5f * v[0], bent = 0.03f + 0.5f * v[1] + 0.05f * wv(go_.turn), wide_ = 4.0f - 3.0f * v[2], far = w * 0.5f + h * bent, cx = w * (0.5f + 0.1f * v[1]), cy = y0 + 0.5f * h, cx2 = cx - w * 0.3f * v[1], hard = 0.4f + 0.45f * v[2];
        float hole = (h < 240.0f ? 0.42f : 0.36f) * h * v[3] * (0.8f + 0.3f * kick) + 3.0f * kick;
        int32_t j;
        for (i = 0; i < 16; i++) {       /* the columns that play, behind it */
            a = i == step ? 0.24f * p_clamp(kick + metal + 0.7f * dust, 0.0f, 1.0f) : 0.0f;
            if (a > 0.02f)
                BAR(15 * i, y0, 15, h, of_scene(VIO, a));
        }
        for (k = 0; k < 2; k++) {        /* two sets of lines that disagree, a row at a time */
            float lean = k ? -0.85f * bent : bent, every = gap * (k ? 1.04f - 0.08f * v[1] : 1.0f);
            uint16_t c;
            whose(k ? KL_AIR : KL_METAL);
            c = of_scene(k ? TEA : PNK, hard + (k ? 0.45f * air : 0.45f * metal));
            for (j = 0; j < go_.rows; j += 2) {
                x = w * 0.5f + lean * ((float)j - cy);
                x -= every * (float)(int)((x + far) / every);
                for (; x < w; x += every)
                    if (x > -4.0f)
                        BAR(x, j, wide_, 2, c);
            }
        }
        whose(KL_VOICE);
        if (v[1] > 0.08f)
            for (k = 0; k < 2; k++) {    /* and rings going out from two places */
                float every = gap * 1.9f, off = every * wv(0.0f);
                a = t * (0.15f + 0.2f * v[1]);
                off += every * (a - (float)(int)a);
                for (r = off; r < 0.62f * w; r += every)
                    hoop(k ? cx2 : cx, k ? cy + 12.0f * wv(go_.turn) : cy, r, 1.0f, 0.0f, 0.0f, 0.0f, of_scene(k ? TEA : PNK, (0.35f + 0.6f * voice) * p_clamp(2.5f * v[1], 0.0f, 1.0f)));
            }
        whose(KL_DUST);
        for (i = 0; i < 5; i++) {
            a = go_.turn * (2.0f + 3.0f * by_chance(i, 5)) + by_chance(i, 1);
            r = h * (0.2f + 0.25f * by_chance(i, 2));
            ball((int32_t)(cx + r * wv(a + 0.25f)), (int32_t)(cy + r * wv(a)), 2 + (int32_t)(4.0f * dust), of_scene(VIO, 0.8f));
        }
        whose(-1);
        if (hole > 2.0f) {
            plate(cx, cy, hole, 1.0f, 0.0f, RGB(10, 9, 13));
            hoop(cx, cy, hole, 1.0f, 0.0f, 0.0f, 0.0f, RGB(233, 228, 218));
            hoop(cx, cy, hole * (1.2f + 0.15f * kick), 1.0f, 0.0f, 0.0f, 0.0f, of_scene(TEA, 0.6f));
        }
        whose(KL_LOW);
        for (i = 0; i <= 40; i++) {      /* the hum */
            a = (float)i * 0.025f;
            curve(was, i == 0, a * w, cy + h * (0.03f + 0.25f * v[1]) * wv(a * (1.0f + v[1]) + 0.05f * t), low > 0.7f ? 2 : 1, of_scene(TEA, 0.15f + 0.85f * low));
        }
        break;
    }
    case 3: {                            /* 47 / SIDE A: THUMB, FLUFF, WARP, GROOVE */
        static const uint8_t LAB[3] = { 215, 48, 31 }, SHN[3] = { 207, 198, 184 }, BLU[3] = { 40, 96, 190 }, YEL[3] = { 242, 183, 5 };
        float cx = w * 0.45f, cy = y0 + h * 0.52f, big_ = h < 240.0f ? h * 0.8f : h * 0.44f, flat = (h < 240.0f ? 0.58f : 1.0f) * (1.0f - 0.5f * v[2]) * (1.0f + 0.12f * v[2] * wv(go_.spin)), slant = v[2] * (0.35f + 0.25f * wv(go_.spin + 0.2f)), px, py;
        for (i = 0; i < 48; i++) {       /* the side's own wave, behind it */
            a = h * 0.3f * (0.1f + 0.5f * low + 0.4f * voice) * (0.4f + 0.6f * by_chance(i, 5));
            whose(KL_LOW);
            BAR(5 * i, cy - a, 3, 2.0f * a, of_scene(BLU, 0.5f));
            whose(KL_FLOOR);
            a *= 0.45f + 0.5f * kick;
            BAR(5 * i, cy - a, 3, 2.0f * a, of_scene(LAB, 0.6f));
        }
        plate(cx, cy, big_, flat, slant, RGB(23, 21, 26));
        for (k = 0; k < 11; k++) {
            r = big_ * (0.99f - 0.057f * (float)k);
            if (k == 5)
                continue;
            n = k == 1 + step % 10;
            whose(n ? KL_VOICE : KL_LOW);
            hoop(cx, cy, r, flat, slant, 9.0f * v[3] * v[3] * (1.0f + voice), 0.13f * (float)k + go_.spin, n && voice + low > 0.2f ? of_scene(YEL, 0.35f + 0.65f * p_clamp(voice + 0.6f * low, 0.0f, 1.0f)) : of_scene(SHN, k ? 0.2f + 0.12f * (float)(k & 1) + 0.2f * air : 0.5f));
        }
        for (k = 0; k < 2; k++)          /* the light on it, which stays where it is */
            for (i = 0; i < 9; i++) {
                r = big_ * (0.4f + 0.065f * (float)i) * (k ? -1.0f : 1.0f);
                BAR(cx + 0.62f * r - 7.0f + slant * 0.78f * r, cy + 0.78f * r * flat, 14, 1, of_scene(SHN, 0.55f));
            }
        whose(KL_FLOOR);
        r = big_ * (0.33f + 0.02f * kick);
        plate(cx, cy, r, flat, slant, of_scene(LAB, 0.95f));
        for (k = 0; k < 2; k++)
            for (i = 0; i < 7 - 2 * k; i++) {   /* its print goes round with it */
                a = go_.spin + 0.075f * (float)i;
                y = r * (0.76f - 0.22f * (float)k) * wv(a);
                BAR(cx + r * (0.76f - 0.22f * (float)k) * wv(a + 0.25f) + slant * y - 2.0f, cy + y * flat - 1.0f, 4, 2, RGB(246, 217, 212));
            }
        ball((int32_t)cx, (int32_t)cy, 3, RGB(10, 9, 13));
        whose(KL_DUST);
        n = (int)(110.0f * v[1]);
        for (i = 0; i < n; i++) {
            a = by_chance(i, 1) + go_.spin;
            r = big_ * p_sqrt(by_chance(i, 2));
            y = r * wv(a);
            BAR(cx + r * wv(a + 0.25f) + slant * y, cy + y * flat, 1.0f + 3.0f * by_chance(i, 4) + 2.0f * dust, 1.0f + 1.6f * dust, of_scene(SHN, 0.65f + 0.35f * dust));
        }
        whose(-1);
        px = w * 0.9f;                   /* the arm. The thumb is on it */
        py = y0 + h * 0.1f;
        x = cx + big_ * (0.93f - 0.5f * v[0]);
        y = cy + big_ * flat * 0.22f - 3.0f * metal * (1.0f - v[0]);
        n = 2 + (int)(5.0f * v[0]);
        for (i = 0; i <= 8; i++) {
            a = (float)i * 0.125f;
            curve(was, i == 0, px + (x - px) * a + 12.0f * 4.0f * a * (1.0f - a), py + (y - py) * a, n, RGB(201, 196, 187));
        }
        ball((int32_t)px, (int32_t)py, 8, RGB(52, 48, 56));
        ball((int32_t)px, (int32_t)py, 4, RGB(120, 114, 108));
        BAR(x - 3.0f - 5.0f * v[0], y - 3.0f - 4.0f * v[0], 7.0f + 10.0f * v[0], 8.0f + 9.0f * v[0], of_scene(LAB, 0.35f + 0.25f * v[0] + 0.4f * kick));
        break;
    }
    case 4: {                            /* 43 / THE CANOPY: PRESS, SLABS, HATCH, HALL */
        static const uint8_t PNK[3] = { 255, 63, 180 }, VIO[3] = { 122, 91, 255 }, LMP[3] = { 255, 226, 214 };
        float cx = w * 0.5f, cy = y0 + h * (0.5f + 0.16f * v[0]), many = 2.5f + 6.5f * v[1], end = h * (0.3f - 0.24f * v[3]), out = w * 0.72f, tip = 0.07f + 0.04f * wv(0.02f * t) + 0.03f * kick, roof = (1.0f - 0.78f * v[0]) * (1.0f - 0.12f * kick), p[8];
        int s, ring;
        for (ring = (int)many + 2; ring >= -1; ring--) {   /* from the outside in: cloth, then the dark behind it */
            for (s = 1; s >= 0; s--) {
                float u = p_clamp(((float)ring + 0.5f * (float)s + 0.5f - 0.5f * go_.flow) / many, 0.0f, 1.3f), e;
                r = end + (out - end) * u * (1.0f + v[3] * (u - 1.0f));
                if (r < end)
                    r = end;
                for (i = 0; i < 4; i++) {
                    x = i == 0 || i == 3 ? -r : r;
                    y = i < 2 ? -r : r;
                    p[2 * i] = cx + x - y * tip;
                    e = y + x * tip;
                    p[2 * i + 1] = cy + (e < 0.0f ? e * roof : e) * (h < 240.0f ? 0.6f : 1.0f);
                }
                a = (0.85f - 0.45f * p_clamp(u, 0.0f, 1.0f)) * (0.7f + 0.3f * kick) + 0.4f * (ring >= 0 && ring == step / 2 % ((int)many + 1) ? metal : 0.0f);
                whose(ring & 1 ? KL_LOW : KL_METAL);
                face(p, s ? of_scene(ring & 1 ? VIO : PNK, a) : RGB(10, 9, 13));
                e = r / 9.0f;            /* its teeth, bitten out of the edge of each */
                if (r > end + 1.0f && e > 2.0f)
                    for (i = 0; i < 4; i++)
                        for (k = 0; k < 7; k++) {
                            float f = ((float)k + 0.5f) / 7.0f, *q = p + 2 * ((i + 1) & 3);
                            float qx = p[2 * i] + (q[0] - p[2 * i]) * f, qy = p[2 * i + 1] + (q[1] - p[2 * i + 1]) * f, small = i == 0 ? e * (0.3f + 0.7f * roof) : e;
                            BAR(qx - 0.5f * e, qy - 0.5f * small, e, small, s ? RGB(10, 9, 13) : of_scene(ring & 1 ? VIO : PNK, a));
                        }
            }
        }
        whose(KL_VOICE);
        for (k = 0; k < 4; k++) {        /* the end of it, and the light there */
            r = end * (0.95f - 0.17f * (float)k);
            a = h < 240.0f ? 0.6f : 1.0f;
            BAR(cx - r, cy - r * a * roof, 2.0f * r, 1, of_scene(LMP, 0.4f));
            BAR(cx - r, cy + r * a, 2.0f * r, 1, of_scene(LMP, 0.4f));
            BAR(cx - r, cy - r * a * roof, 1, r * a * (1.0f + roof), of_scene(LMP, 0.4f));
            BAR(cx + r, cy - r * a * roof, 1, r * a * (1.0f + roof), of_scene(LMP, 0.4f));
        }
        r = end * (0.08f + 0.84f * v[2]);
        a = h < 240.0f ? 0.6f : 1.0f;
        BAR(cx - r, cy - r * a * roof, 2.0f * r, r * a * (1.0f + roof), of_scene(LMP, 0.55f + 0.2f * v[2] + 0.25f * voice));
        for (i = 0; i < 24; i++)
            if (by_chance(i, (int)(t * 8.0f)) < 0.8f * dust + 0.3f * air)
                BAR(w * by_chance(i, 3), y0 + h * by_chance(i, 4), 2, 2, of_scene(LMP, 0.9f));
        break;
    }
    case 5: {                            /* 45 / VEGA: LIMP, BLOCKS, RUBBER, SULK */
        static const uint8_t HUES[4][3] = { { 215, 48, 31 }, { 226, 160, 8 }, { 40, 88, 172 }, { 236, 48, 32 } };
        static const uint8_t LANE_OF[5] = { KL_LOW, KL_VOICE, KL_DUST, KL_METAL, KL_AIR };
        float R = 34.0f - 19.0f * v[1], cx = w * 0.5f, sulk = v[3] * v[3], cy = y0 + h * (0.5f + 0.16f * sulk), far = (h < 240.0f ? 70.0f : 95.0f) + 130.0f * v[1], limp = core.b.step & 4u ? 1.0f : -1.0f, push = (0.05f + 0.95f * v[2]) * (1.0f + (0.2f + 0.5f * v[2]) * (kick > voice ? kick : voice));
        int row, col, rows = (int)(h * 0.72f / (1.5f * R)) + 1, cols = (int)(w * 0.5f / (1.732f * R)) + 2;
        for (row = -rows; row <= rows; row++)
            for (col = -cols; col <= cols; col++) {
                float X = 1.732f * R * ((float)col + 0.5f * (float)(row & 1)), Y = 1.5f * R * (float)row, d2 = X * X + Y * Y, size, hit, dim, turn, e[14];
                if (d2 > far * far)
                    continue;
                size = 1.0f + push * p_exp2(-d2 / (h < 240.0f ? 3600.0f : 8000.0f));
                x = cx + X * size * 0.8f + (row & 1 ? 1.0f : -0.4f) * v[0] * R * (0.45f + 0.55f * kick) * limp;
                y = cy + Y * size * 0.8f * (1.0f - 0.4f * sulk) + sulk * X * X * 0.004f;
                r = R * size * 0.8f;
                if (y + 1.2f * r < 0.0f || y - 1.2f * r > (float)go_.rows)
                    continue;
                whose(LANE_OF[(unsigned)(col + 2 * row + 50) % 5u]);
                if (broken(4.0f * (float)(row + col)))
                    r *= 0.8f;
                hit = lit_of(LANE_OF[(unsigned)(col + 2 * row + 50) % 5u]) * (by_chance(col, row + 9 * (int)(core.b.step >> 2)) < 0.5f ? 1.0f : 0.25f);
                k = d2 < 2.9f * R * R * (1.0f + v[1]) ? 3 : (X + Y) < -50.0f ? 0 : (X + Y) < 70.0f ? 1 : 2;
                dim = (0.72f - 0.3f * p_clamp(d2 / 26000.0f, 0.0f, 1.0f)) * (1.0f - 0.68f * sulk);
                turn = 0.5f + 0.5f * wv(0.06f * t - 0.004f * p_sqrt(d2));
                turn = k == 3 ? 1.0f - turn : turn;   /* which of its faces has the light: that turns it over */
                e[0] = x;                e[1] = y - r * (1.0f - 0.4f * sulk);
                e[2] = x + 0.866f * r;   e[3] = y - 0.5f * r * (1.0f - 0.4f * sulk);
                e[4] = x + 0.866f * r;   e[5] = y + 0.5f * r * (1.0f - 0.4f * sulk);
                e[6] = x;                e[7] = y + r * (1.0f - 0.4f * sulk);
                e[8] = x - 0.866f * r;   e[9] = y + 0.5f * r * (1.0f - 0.4f * sulk);
                e[10] = x - 0.866f * r;  e[11] = y - 0.5f * r * (1.0f - 0.4f * sulk);
                for (i = 0; i < 3; i++) {
                    static const uint8_t OF[3][3] = { { 5, 0, 1 }, { 3, 4, 5 }, { 1, 2, 3 } };
                    float p[8];
                    p[0] = x;
                    p[1] = y;
                    for (n = 0; n < 3; n++) {
                        p[2 + 2 * n] = e[2 * OF[i][n]];
                        p[3 + 2 * n] = e[2 * OF[i][n] + 1];
                    }
                    a = i == 0 ? 0.4f + 0.95f * turn : i == 1 ? 0.75f : 1.0f - 0.72f * turn;
                    face(p, of_scene(HUES[k], a * dim + 0.55f * hit));
                }
            }
        whose(KL_AIR);
        for (i = 0; i < (int)(12.0f * v[3]); i++)   /* its own weather */
            BAR(w * by_chance(i, 1), y0 + (float)((int)(t * 40.0f + 240.0f * by_chance(i, 2)) % (int)h), 1, 6, of_scene(HUES[2], 0.8f));
        break;
    }
    case 6: {                            /* 35 / VIOLET SKYLINE: SWARM, DUSK, SKIN, AWAY */
        static const uint8_t PNK[3] = { 255, 85, 255 }, BLU[3] = { 85, 85, 255 }, DEE[3] = { 170, 0, 170 }, WHT[3] = { 255, 255, 255 };
        float near_ = 1.0f - 0.68f * v[3], shore = y0 + (float)((int)(h * (0.8f - 0.14f * v[2]) / 4.0f) * 4), room = shore - y0, mx = w * 0.72f, my = y0 + room * (0.62f - 0.36f * v[1]), mr = h * 0.14f * (1.0f - 0.4f * v[3]) * (1.0f + 0.08f * kick);
        int far, tops[40];
        for (k = 0; k < 8; k++)          /* the last of the light */
            BAR(0, y0 + room * (0.4f + 0.075f * (float)k), w, room * 0.075f + 1.0f, of_scene(DEE, (1.0f - v[1]) * 0.07f * (float)(k + 1)));
        whose(KL_AIR);
        for (i = 0; i < 44; i++)
            if (by_chance(i, 8) < v[1])
                BAR(w * by_chance(i, 1), y0 + room * by_chance(i, 2), 1 + (i & 1), 1 + (i & 1), of_scene(i % 3 ? WHT : BLU, 0.45f + (by_chance(i, (int)(t * 4.0f)) < air ? 0.5f : 0.0f)));
        whose(KL_FLOOR);
        for (k = 0; k < (int)(mr * 0.5f); k++) {
            a = ((float)k + 0.5f) * 4.0f - mr;
            n = (int)(p_sqrt(above0(mr * mr - a * a)) / 4.0f) * 4;
            BAR(mx - (float)n - 6.0f * voice - 3.0f, my + a, 2 * n + 6 + (int)(12.0f * voice), 1, of_scene(DEE, 0.7f));
            BAR(mx - (float)n, my + a - 1.0f, 2 * n, 3, of_scene(PNK, 0.6f + 0.2f * (1.0f - v[1]) + 0.2f * kick));
        }
        for (i = 0; i < 40; i++)
            tops[i] = (int)shore;
        whose(KL_VOICE);
        for (far = 0; far < 3; far++) {  /* the town, the nearest last */
            for (i = 0, k = -far; k < 40; i++) {   /* (cells of 6 by 6) */
                int broad = 2 + (int)((2.0f + 5.0f * by_chance(i, 20 + far)) * (0.4f + 0.6f * near_)), top_, q;
                a = room * near_ * (1.0f - 0.2f * (float)far) * (0.22f + 0.62f * by_chance(i, 30 + far));
                n = 1 + (int)(a / 6.0f);
                top_ = (int)shore - 6 * n;
                BAR(6 * k, top_, 6 * broad, 6 * n, of_scene(DEE, 0.1f + 0.1f * (float)far));
                BAR(6 * k, top_, 6 * broad, 1, of_scene((i + far) % 5 == step / 4 ? PNK : DEE, 0.35f + 0.15f * (float)far + 0.5f * ((i + far) % 5 == step / 4 ? kick : 0.0f)));
                for (q = k < 0 ? 0 : k; q < k + broad && q < 40; q++)
                    tops[q] = top_ < tops[q] ? top_ : tops[q];
                if (top_ < go_.rows)
                    for (q = 1; q < n; q++) {
                        int z, j = top_ + 6 * q;
                        if (j < -4 || j > go_.rows)
                            continue;
                        for (z = 1; z < broad - 1; z++) {
                            float kind = by_chance(i * 31 + z, q + 90 * far);
                            if (kind < 0.04f + 0.6f * v[0])
                                BAR(6 * (k + z) + 1, j + 1, 3, 3, of_scene((z + q) % 4 == 0 ? WHT : (z + q) % 4 == 1 ? BLU : PNK, 0.35f + 0.12f * (float)far + 0.5f * ((z + q + i) % 3 == 0 ? dust : (z + q + i) % 3 == 1 ? voice : low)));
                        }
                    }
                k += broad + (by_chance(i, 40 + far) < 0.3f);
            }
            if (far == 0) {              /* the mast */
                BAR(w * 0.3f, shore - room * near_ * 0.95f, 1, room * near_ * 0.95f, of_scene(WHT, 0.4f));
                BAR(w * 0.3f - 1.0f, shore - room * near_ * 0.95f - 3.0f, 3, 3, of_scene(PNK, 0.35f + 0.65f * metal));
            }
        }
        BAR(0, shore, w, y0 + h - shore, RGB(10, 5, 18));
        whose(KL_LOW);
        BAR(0, shore, w, 1, of_scene(PNK, 0.4f + 0.6f * low));
        for (k = 1; (y = shore + 4.0f * (float)k) < y0 + h; k++) {   /* and the water it stands in */
            float shake = (0.6f + 5.0f * v[2]) * (0.25f + voice + 0.5f * low) * wv(0.2f * (float)k - 2.0f * go_.sway), up = shore - 4.0f * (float)k * (2.4f - 1.2f * v[2]);
            for (i = 0; i < 40; i++) {
                n = i + (int)(shake + 40.0f) - 40;
                n = n < 0 ? 0 : n > 39 ? 39 : n;
                if ((float)tops[n] < up && !broken(6.0f * (float)i + 5.0f * (float)k))
                    BAR(6 * i, y, 6, 1 + (k & 1), of_scene(DEE, p_clamp(0.3f + 0.5f * v[2] - 0.02f * (float)k + 0.3f * voice, 0.12f, 1.0f)));
            }
            BAR(mx - mr * (0.4f + 0.6f * by_chance(k, 1)) + 5.0f * shake, y + 2.0f, mr * (0.9f + 0.9f * by_chance(k, 2)), 1, of_scene(PNK, 0.4f + 0.5f * voice));
        }
        whose(KL_DUST);
        n = 2 + (int)(64.0f * v[0]);
        for (i = 0; i < n; i++) {        /* and what flies */
            float speed = 0.05f + 0.13f * by_chance(i, 3);
            r = (0.1f + 0.5f * by_chance(i, 4)) * (1.0f + 0.5f * dust) * (1.0f - 0.35f * v[3]);
            x = mx + w * r * wv(t * speed + by_chance(i, 1));
            y = my + room * 0.6f * r * wv(t * speed * 1.37f + by_chance(i, 2));
            if (y > shore)
                continue;
            k = by_chance(i, (int)(t * 9.0f)) < 0.5f;
            BAR(x, y, 1, 1, of_scene(WHT, 0.9f));
            BAR(x - 2.0f, y - (float)k, 2, 1, of_scene(i % 5 ? WHT : PNK, 0.6f + 0.4f * dust));
            BAR(x + 1.0f, y - (float)k, 2, 1, of_scene(i % 5 ? WHT : PNK, 0.6f + 0.4f * dust));
        }
        break;
    }
    default: {                           /* 46 / PHOSPHOR TUNNEL: STEAM, LEAK, DROP, BURY */
        static const uint8_t GRN[3] = { 85, 255, 85 }, CYA[3] = { 85, 255, 255 }, HOT[3] = { 216, 255, 216 };
        float half = h * 0.47f, broad = h < 240.0f ? w * 0.44f : half, cx = w * 0.5f, cy = y0 + h * 0.5f, foot = cy + half - 3.0f, mid = cy + half * 0.42f * v[3], size = half * (0.92f - 0.4f * v[3]) * (1.0f + 0.07f * kick), across = size * (h < 240.0f ? 1.5f : 1.0f), smaller = 0.25f + 0.68f * v[2], tilt = 0.3f + 0.12f * wv(0.3f * go_.beam);
        int turns = 1 + (int)(7.0f * v[2] + 0.5f), all, head;
        BAR(cx - broad - 5.0f, cy - half - 5.0f, 2.0f * broad + 10.0f, 2.0f * half + 10.0f, RGB(24, 28, 34));
        BAR(cx - broad, cy - half, 2.0f * broad, 2.0f * half, RGB(3 + (int)(9.0f * v[0]), 8 + (int)((22.0f + 16.0f * air) * v[0]), 6 + (int)(14.0f * v[0])));
        for (i = -4; i <= 4; i++) {
            BAR(cx + broad * 0.2f * (float)i, cy - half, 1, 2.0f * half, of_scene(GRN, 0.1f + 0.2f * metal));
            BAR(cx - broad, cy + half * 0.2f * (float)i, 2.0f * broad, 1, of_scene(GRN, 0.1f + 0.2f * metal));
        }
        whose(KL_VOICE);
        all = turns * 30;
        head = (int)((go_.beam - (float)(int)go_.beam) * (float)all);
        for (k = v[0] > 0.12f ? 0 : 1; k < 2; k++)   /* first what the glass keeps of it, then the beam */
            for (i = 0; i <= all; i++) {
                float at = (float)i / 30.0f, in = (float)i / (float)all, f = 1.0f - smaller * in, q = at + 0.08f * go_.beam * 6.28f + 0.2f * in * v[2];
                f *= 1.0f + (0.01f + 0.05f * low) * wv(9.0f * at + go_.beam * 6.0f);
                x = cx + across * f * wv(q);
                y = mid - size * f * (0.8f * wv(2.0f * at + 0.3f * go_.beam) - tilt * wv(q + 0.25f)) * 0.85f;
                y = p_clamp(y, cy - half + 1.0f, cy + half - 3.0f);
                if (k || !(i & 1))
                    curve(was, i == 0, k ? x : x - 1.0f - 2.0f * v[0], k ? y : y - 1.0f - 2.0f * v[0], k ? 1 : 3 + (int)(4.0f * v[0]), of_scene(GRN, (k ? 0.62f + 0.38f * voice : 0.1f + 0.18f * v[0]) * (1.0f - 0.3f * v[3]) * (1.0f - 0.35f * in)));
                if (k && i == head)
                    ball((int32_t)x, (int32_t)y, 2 + (int32_t)(3.0f * kick), of_scene(HOT, 1.0f));
            }
        whose(KL_DUST);
        n = 1 + (int)(24.0f * v[1]);
        for (i = 0; i < n; i++) {        /* light runs off it */
            a = go_.leak * (0.4f + 0.35f * by_chance(i, 3)) + by_chance(i, 4);
            k = (int)a;
            a -= (float)k;
            x = cx + across * 0.95f * (2.0f * by_chance(i, k) - 1.0f);
            y = mid + (foot - mid) * a * a;
            BAR(x, y, a > 0.93f ? 9 : 1, a > 0.93f ? 1.0f : 3.0f + 9.0f * a, of_scene(CYA, 0.55f + 0.45f * (dust > voice ? dust : voice)));
        }
        if (v[1] > 0.04f)
            for (i = 0; i < 30; i++) {
                a = half * 0.2f * v[1] + (1.0f + 2.0f * voice) * wv(0.11f * (float)i + 0.4f * go_.leak);
                a = above0(a);
                BAR(cx - broad + 2.0f * broad * (float)i / 30.0f, cy + half - a, 2.0f * broad / 30.0f, a, of_scene(CYA, 0.22f + 0.3f * voice));
            }
        whose(KL_LOW);
        n = (int)(11.0f * v[3]);
        for (k = 0; k < n; k++)          /* what is over it: beds of lines */
            for (i = 0; i < 24; i++)
                BAR(cx - broad + 2.0f * broad * (float)i / 24.0f, cy - half + half * 0.09f * (float)(k + 1) + 2.5f * wv(0.06f * (float)i + 0.13f * (float)k), 2.0f * broad / 24.0f, 1, of_scene(GRN, 0.22f + 0.02f * (float)k + 0.3f * low));
        break;
    }
    }
    whose(-1);
}
#undef BAR
#endif
