/* SPDX-License-Identifier: MPL-2.0 */
/* A sauna full of bears (big, bearded, in towels), in one color of loose ink on black. SWEATBOX's room, and the place of TENEMENT's
 * SWEATBOX scene. An app.c includes it after its own headers; it needs p_math.h's helpers and a canvas 240 wide, and no more.
 * The feel is a hand-inked T-shirt's; every figure here is drawn from its own numbers, none is traced.
 *   THE LINES    curves through a few points each, with a width that wanders as a brush's does. Each kick inks them again, a hair
 *                off where they were; between kicks they stand still
 *   WHAT MOVES   only what sounds, by how much it does (core.h, the screen's): the kick drops heads and bellies, the bass leans them,
 *                the drip falls off a pipe, the drone is the steam, a tick glints on the tiles. A thing on the wall shakes as far as
 *                it rings, and the bear under it has his hand on it for as long
 *   THE CUT      the light goes. Each bang wakes one more of them; past half way they stomp. The kick back: water on the stones
 * It draws into the canvas as ink (0..255, and in the high byte how hot), and colors that in one pass at the end: no memory of its
 * own but the tables. Coordinates are pixels of a 240 x 240 room; a shorter canvas is a window on it.
 *   BR_LIST      a page that has finer points than those defines it (how many floats): then nothing is drawn. The same lines and shapes
 *                are written down in br_list instead, each with how bright it is, for the page to draw as sharp as it can */
#define BR_KEYS 16
enum { BR_DUCT, BR_PIPE, BR_SHEET };
static const uint8_t BR_KIND[BR_KEYS] = {   /* the sixteen on the wall, as SWEATBOX's core has them */
    BR_DUCT, BR_DUCT, BR_SHEET, BR_SHEET, BR_DUCT, BR_PIPE, BR_PIPE, BR_PIPE, BR_PIPE, BR_PIPE, BR_PIPE, BR_PIPE, BR_SHEET, BR_SHEET, BR_SHEET, BR_SHEET
};
typedef struct {
    float kick, bass, tick, drip, drone, foot, heat, lamp, g[BR_KEYS];
    int cut;                             /* the beat is out */
    uint32_t backs;                      /* how many times it came back */
    uint16_t ink;                        /* RGB565 */
    uint16_t things;                     /* which of the sixteen hang there, a bit each (all: 0xFFFF) */
    float sweat, door;                   /* 0..1: how much runs down; how far the door on the right stands open */
} br_see;

typedef struct { float x, y; } br_pt;
typedef struct { float a, b, c, d, x, y; } br_xf;   /* x' = a x + b y + x, y' = c x + d y + y */

#define BR_NPT 160
static br_pt br_p[BR_NPT];               /* the curve being drawn, in pixels */
static int br_n;
static int32_t br_h, br_y0;              /* rows of the canvas, and the room's row at its top */
static float br_ceil;                    /* the ceiling: 0, or as far over it as a taller picture goes (below 0) */
static uint32_t br_ink_seed;             /* which inking this is */
static struct { float reach[4], wake[4], steam, wob, glint; int8_t key[4]; float was[BR_KEYS]; uint32_t backs, clock; float k_was, d_was, t_was, dy, dv; int16_t dx, gx, gy; } br;

static uint32_t br_hash(uint32_t a, uint32_t b)
{
    a = a * 2654435761u ^ b * 0x9E3779B1u;
    a ^= a >> 15; a *= 0x2C1B3C6Du; a ^= a >> 12;
    return a;
}
static float br_rnd(uint32_t a, uint32_t b) { return (float)(br_hash(a, b) & 1023u) * (1.0f / 511.5f) - 1.0f; }   /* -1..1 */
static float br_abs(float x) { return x < 0.0f ? -x : x; }
static float br_mix(float a, float b, float k) { return a + (b - a) * k; }

/* ------------------------------------------------------------------- ink --- */
static int32_t br_pen = 255, br_hot;     /* how much ink; how hot. br_pen < 0: it scratches ink away */

#ifdef BR_LIST
static float br_list[BR_LIST], br_lit[BR_KEYS + 2];
static int br_listed;
static float br_shine(float x)           /* how lit it is there */
{
    int k;
    x = p_clamp((x + 7.0f) * (1.0f / 15.0f), 0.0f, 16.99f);
    k = (int)x;
    return br_mix(br_lit[k], br_lit[k + 1], x - (float)k) * (1.0f / 256.0f);
}
static float *br_note(int n)
{
    float *o = br_list + br_listed;
    if (br_listed + n > BR_LIST)
        return 0;
    br_listed += n;
    return o;
}
/* 1, how bright (-1: black), how hot, from x y, to x y, how wide at either end */
static void br_line(br_pt a, br_pt b, float w0, float w1)
{
    float *o = br_note(9);
    if (!o)
        return;
    o[0] = 1.0f;
    o[1] = br_pen < 0 ? -1.0f : (float)br_pen * (1.0f / 255.0f) * br_shine(0.5f * (a.x + b.x));
    o[2] = (float)br_hot * (1.0f / 255.0f);
    o[3] = a.x; o[4] = a.y; o[5] = b.x; o[6] = b.y; o[7] = w0; o[8] = w1;
}
#else
static void br_line(br_pt a, br_pt b, float w0, float w1)
{
    float dx = b.x - a.x, dy = b.y - a.y, m, len, k;
    int32_t i, i1, j, j1, steep = br_abs(dy) > br_abs(dx), c, w, dc, dw, pen = br_pen, most, along, across;
    uint32_t hot = (uint32_t)br_hot << 8;
    a.y -= (float)br_y0;
    b.y -= (float)br_y0;
    if ((a.y < -4.0f && b.y < -4.0f) || (a.y > (float)br_h + 4.0f && b.y > (float)br_h + 4.0f))
        return;
    if (steep) {
        float t = a.x; a.x = a.y; a.y = t;
        t = b.x; b.x = b.y; b.y = t;
        t = dx; dx = dy; dy = t;
    }
    if (dx < 0.0f) {
        br_pt t = a; a = b; b = t;
        k = w0; w0 = w1; w1 = k;
        dx = -dx; dy = -dy;
    }
    len = dx < 0.01f ? 0.01f : dx;
    m = p_clamp(dy / len, -1.0f, 1.0f);
    k = 0.5f * (1.0f + 0.414f * m * m);  /* half a width, measured across the pixels it is counted in */
    i = (int32_t)(p_clamp(a.x - 0.4f, -8.0f, 260.0f) + 8.5f) - 8;
    i1 = (int32_t)(p_clamp(b.x + 0.4f, -8.0f, 260.0f) + 8.5f) - 8;
    most = steep ? 240 : br_h;           /* pixels across, and along; and how far one of each is in the canvas */
    j = steep ? br_h : 240;
    along = steep ? 240 : 1;
    across = steep ? 1 : 240;
    i = i < 0 ? 0 : i;
    i1 = i1 >= j ? j - 1 : i1;
    /* from here in 256ths of a pixel (c and w: 65536ths) */
    c = (int32_t)(65536.0f * p_clamp(a.y + m * ((float)i - a.x), -400.0f, 700.0f));
    w = (int32_t)(65536.0f * k * w0);
    dc = (int32_t)(65536.0f * m);
    dw = i1 > i ? (int32_t)(65536.0f * k * (w1 - w0)) / (i1 - i) : 0;
    for (; i <= i1; i++, c += dc, w += dw) {
        int32_t half = (w >> 8) + 128, at = c >> 8, cov, o, v;
        uint16_t *px;
        j = (at - half + 255) >> 8;
        j1 = (at + half) >> 8;
        j = j < 0 ? 0 : j;
        j1 = j1 >= most ? most - 1 : j1;
        for (px = cv_px + i * along + j * across; j <= j1; j++, px += across) {
            cov = (j << 8) - at;
            cov = half - (cov < 0 ? -cov : cov);
            cov = cov > 256 ? 256 : cov;
            o = *px;
            if (pen < 0) {
                v = 255 - (255 * cov >> 8);
                if ((o & 255) > v)
                    *px = (uint16_t)((o & 0xFF00) | v);
            } else if ((v = pen * cov >> 8) > (o & 255))
                *px = (uint16_t)((hot > ((uint32_t)o & 0xFF00u) ? hot : (uint32_t)o & 0xFF00u) | (uint32_t)v);
        }
    }
}
#endif

/* a curve through n points: where they are by f, then wandering a little. Kept in br_p */
static void br_curve(const br_xf *f, const int8_t *q, int n, int closed, uint32_t id)
{
    br_pt c[4];
    int i, j, s, span = closed ? n : n - 1;
    br_n = 0;
#ifndef BR_LIST
    {                                    /* wholly over or under the canvas: no need to work it out */
        float lo = 1000.0f, hi = -1000.0f;
        for (i = 0; i < n; i++) {
            float y = f->c * (float)q[2 * i] + f->d * (float)q[2 * i + 1] + f->y;
            lo = y < lo ? y : lo;
            hi = y > hi ? y : hi;
        }
        if (hi < (float)br_y0 - 16.0f || lo > (float)(br_y0 + br_h) + 16.0f)
            return;
    }
#endif
    for (i = 0; i < span; i++) {
        float l;
        for (j = 0; j < 4; j++) {
            int k = i + j - 1;
            float x, y, r = 0.35f + br.wob;
            k = closed ? (k + n) % n : k < 0 ? 0 : k > n - 1 ? n - 1 : k;
            x = (float)q[2 * k];
            y = (float)q[2 * k + 1];
            c[j].x = f->a * x + f->b * y + f->x + r * br_rnd(id * 64u + (uint32_t)k, br_ink_seed);
            c[j].y = f->c * x + f->d * y + f->y + r * br_rnd(id * 64u + (uint32_t)k, br_ink_seed + 77u);
        }
        l = br_abs(c[2].x - c[1].x) + br_abs(c[2].y - c[1].y);
        s = l < 5.0f ? 2 : l < 12.0f ? 3 : l < 30.0f ? 5 : 8;
        for (j = 0; j < s && br_n < BR_NPT - 1; j++) {
            float t = (float)j / (float)s, t2 = t * t, t3 = t2 * t;
            float w0 = -0.5f * t3 + t2 - 0.5f * t, w1 = 1.5f * t3 - 2.5f * t2 + 1.0f, w2 = -1.5f * t3 + 2.0f * t2 + 0.5f * t, w3 = 0.5f * (t3 - t2);
            br_p[br_n].x = w0 * c[0].x + w1 * c[1].x + w2 * c[2].x + w3 * c[3].x;
            br_p[br_n++].y = w0 * c[0].y + w1 * c[1].y + w2 * c[2].y + w3 * c[3].y;
        }
        if (i == span - 1)
            br_p[br_n++] = c[2];
    }
}

static void br_stroke(float w, uint32_t id)      /* br_p, thick and thin, thin at both ends */
{
    int i;
    float a, b = 0.55f;
    for (i = 0; i + 1 < br_n; i++) {
        a = b;
        b = i + 2 == br_n ? 0.6f : 1.0f + 0.32f * br_rnd(id + (uint32_t)i / 3u, br_ink_seed + 5u);
        br_line(br_p[i], br_p[i + 1], w * a, w * b);
    }
}

#ifdef BR_LIST
static void br_fill(int32_t v)           /* 2, how bright, how hot, how many points, and they: x y */
{
    float *o = br_note(4 + 2 * br_n);
    int i;
    if (!o)
        return;
    o[0] = 2.0f;
    o[1] = v ? (float)(v & 255) * (1.0f / 255.0f) * br_shine(br_p[0].x) : -1.0f;
    o[2] = (float)(v >> 8) * (1.0f / 255.0f);
    o[3] = (float)br_n;
    for (i = 0; i < br_n; i++) {
        o[4 + 2 * i] = br_p[i].x;
        o[5 + 2 * i] = br_p[i].y;
    }
}
#else
static int8_t br_xn[240];                /* how many times an outline crosses each row, and where */
static int16_t br_xx[240][8];
static void br_fill(int32_t v)           /* inside br_p: v (0 black, 255 ink; how hot over that) */
{
    int32_t i, j, k, y, y1, lo = 239, hi = 0;
    if (!br_n)
        return;
    for (i = 0; i < 240; i++)
        br_xn[i] = 0;
    for (i = 0; i < br_n; i++) {
        br_pt a = br_p[i], b = br_p[i + 1 < br_n ? i + 1 : 0];
        float m;
        if (a.y > b.y) {
            br_pt t = a; a = b; b = t;
        }
        a.y -= (float)br_y0;
        b.y -= (float)br_y0;
        if (b.y <= 0.0f || a.y >= (float)br_h || b.y - a.y < 0.001f)
            continue;
        m = (b.x - a.x) / (b.y - a.y);
        y = a.y <= 0.0f ? 0 : (int32_t)(a.y + 0.9999f);
        y1 = b.y >= (float)br_h ? br_h : (int32_t)(b.y + 0.9999f);
        lo = y < lo ? y : lo;
        hi = y1 > hi ? y1 : hi;
        for (; y < y1; y++)
            if (br_xn[y] < 8)
                br_xx[y][br_xn[y]++] = (int16_t)(p_clamp(a.x + m * ((float)y - a.y), -4.0f, 244.0f) + 0.5f + 4.0f);
    }
    for (y = lo; y < hi; y++) {
        int16_t *x = br_xx[y];
        uint16_t *row = cv_px + y * 240;
        int n = br_xn[y];
        for (i = 1; i < n; i++)
            for (j = i; j > 0 && x[j - 1] > x[j]; j--) {
                int16_t t = x[j]; x[j] = x[j - 1]; x[j - 1] = t;
            }
        for (i = 0; i + 1 < n; i += 2)
            for (k = x[i] < 4 ? 0 : x[i] - 4; k < x[i + 1] - 4 && k < 240; k++)
                *(volatile uint16_t *)&row[k] = (uint16_t)v;
    }
}
#endif

#define N2(q) ((int)(sizeof(q) / 2))
static void br_shape(const br_xf *f, const int8_t *q, int n, float w, uint32_t id)   /* black inside, ink around */
{
    br_curve(f, q, n, 1, id);
    br_fill(0);
    br_stroke(w, id);
}
static void br_open(const br_xf *f, const int8_t *q, int n, float w, uint32_t id)
{
    br_curve(f, q, n, 0, id);
    br_stroke(w, id);
}
static br_pt br_at(const br_xf *f, float x, float y)
{
    br_pt p;
    p.x = f->a * x + f->b * y + f->x;
    p.y = f->c * x + f->d * y + f->y;
    return p;
}
static void br_seg(const br_xf *f, float x0, float y0, float x1, float y1, float w)
{
    br_line(br_at(f, x0, y0), br_at(f, x1, y1), w, 0.6f * w);
}
/* n hairs in an oval, lying along (dx, dy), fanning out from its middle by fan */
static void br_hair(const br_xf *f, float x, float y, float rx, float ry, int n, float dx, float dy, float fan, float w, uint32_t id)
{
    int i;
    for (i = 0; i < n; i++) {
        float u = br_rnd(id, 3u * (uint32_t)i), v = br_rnd(id, 3u * (uint32_t)i + 1u), l = 0.8f + 0.3f * br_rnd(id, 3u * (uint32_t)i + 2u);
        if (u * u + v * v > 1.0f)
            u *= 0.6f, v *= 0.6f;
        br_seg(f, x + u * rx, y + v * ry, x + u * rx + l * (dx + fan * u), y + v * ry + l * (dy + 0.4f * fan * v), w);
    }
}

/* ----------------------------------------------------------------- limbs --- */
typedef struct { float s, u, e, f, w; } br_fat;       /* half its width at the shoulder, upper arm, elbow, forearm, wrist */

static float br_norm(br_pt *d)
{
    float l = p_sqrt(d->x * d->x + d->y * d->y + 0.0001f);
    d->x /= l;
    d->y /= l;
    return l;
}
/* the elbow, for a shoulder, a hand and two lengths; the hand comes back if it is out of reach */
static br_pt br_bend(br_pt s, br_pt *h, float l1, float l2, float side)
{
    br_pt d, e;
    float l, a, b;
    d.x = h->x - s.x;
    d.y = h->y - s.y;
    l = br_norm(&d);
    if (l > 0.985f * (l1 + l2)) {
        l = 0.985f * (l1 + l2);
        h->x = s.x + d.x * l;
        h->y = s.y + d.y * l;
    }
    a = (l1 * l1 - l2 * l2 + l * l) / (2.0f * l);
    a = p_clamp(a, -l1, l1);             /* a hand on its own shoulder: folded, not a spike */
    b = l1 * l1 - a * a;
    b = b > 0.0f ? side * p_sqrt(b) : 0.0f;
    e.x = s.x + d.x * a - d.y * b;
    e.y = s.y + d.y * a + d.x * b;
    return e;
}
static br_pt br_off(br_pt a, br_pt b, float t, br_pt n, float r)
{
    br_pt p;
    p.x = br_mix(a.x, b.x, t) + n.x * r;
    p.y = br_mix(a.y, b.y, t) + n.y * r;
    return p;
}
enum { BR_OPEN = 1, BR_FIST = 2, BR_FOOT = 4, BR_FLIP = 8 };
static const br_xf BR_ID = { 1, 0, 0, 1, 0, 0 };

static void br_limb(br_pt s, br_pt e, br_pt h, const br_fat *r, float w, int kind, uint32_t id)
{
    br_pt u, v, nu, nv, nb, q[14];
    float hl, z = r->w;
    int i, k, n = 0;
    u.x = e.x - s.x; u.y = e.y - s.y; br_norm(&u);
    v.x = h.x - e.x; v.y = h.y - e.y; hl = br_norm(&v);
    nu.x = -u.y; nu.y = u.x;
    nv.x = -v.y; nv.y = v.x;
    nb.x = nu.x + nv.x; nb.y = nu.y + nv.y; br_norm(&nb);
    /* the hand (or the foot) goes behind the wrist's end */
    q[n++] = br_off(s, e, 0.10f, nu, r->s);
    q[n++] = br_off(s, e, 0.52f, nu, r->u);
    q[n++] = br_off(e, e, 0.0f, nb, r->e);
    q[n++] = br_off(e, h, 0.32f, nv, r->f);
    q[n++] = br_off(e, h, 1.0f, nv, r->w);
    q[n++] = br_off(e, h, 1.0f, nv, -r->w);
    q[n++] = br_off(e, h, 0.32f, nv, -r->f);
    q[n++] = br_off(e, e, 0.0f, nb, -r->e);
    q[n++] = br_off(s, e, 0.52f, nu, -r->u);
    q[n++] = br_off(s, e, 0.10f, nu, -r->s);
    q[n++] = br_off(s, e, -0.30f * r->s / (r->s + 6.0f), nu, 0.0f);
    /* a curve through them, in the pixels' own numbers */
    br_n = 0;
    for (i = 0; i < n; i++) {
        br_pt c[4];
        for (k = 0; k < 4; k++) {
            int j = (i + k - 1 + n) % n;
            c[k] = q[j];
            c[k].x += (0.3f + br.wob) * br_rnd(id + (uint32_t)j, br_ink_seed);
            c[k].y += (0.3f + br.wob) * br_rnd(id + (uint32_t)j, br_ink_seed + 9u);
        }
        for (k = 0; k < 4; k++) {
            float t = 0.25f * (float)k, t2 = t * t, t3 = t2 * t;
            float w0 = -0.5f * t3 + t2 - 0.5f * t, w1 = 1.5f * t3 - 2.5f * t2 + 1.0f, w2 = -1.5f * t3 + 2.0f * t2 + 0.5f * t, w3 = 0.5f * (t3 - t2);
            br_p[br_n].x = w0 * c[0].x + w1 * c[1].x + w2 * c[2].x + w3 * c[3].x;
            br_p[br_n++].y = w0 * c[0].y + w1 * c[1].y + w2 * c[2].y + w3 * c[3].y;
        }
    }
    br_fill(0);
    if (kind & BR_OPEN) {                /* where it joins the body there is no line: a part of the outline each side */
        int m = br_n, a = kind & BR_FLIP ? 0 : 4;
        br_n = a ? 36 : 40;
        for (i = 0; i < br_n - 0; i++)
            br_p[i] = br_p[(i + a) % m];
        br_stroke(w, id);
    } else {
        br_p[br_n++] = br_p[0];
        br_stroke(w, id);
    }
    {                                    /* hair, from the elbow down */
        br_xf f;
        f.a = v.x; f.b = nv.x; f.c = v.y; f.d = nv.y; f.x = e.x; f.y = e.y;
        for (i = 0; i < (int)(hl * 0.55f); i++) {
            float a = hl * (0.12f + 0.42f * (1.0f + br_rnd(id, 40u + (uint32_t)i))), b = 0.82f * r->f * br_rnd(id, 90u + (uint32_t)i);
            br_seg(&f, a, b, a + 3.0f, b * 0.8f, 0.7f);
        }
        f.x = h.x; f.y = h.y;
        if (kind & BR_FOOT)
            return;
        {
            static const int8_t MITT[] = { -2,-9, 4,-11, 10,-9, 14,-4, 14,4, 10,9, 4,10, -2,8 };
            static const int8_t THUMB[] = { 1,-8, 6,-14, 11,-13, 9,-8 };
            float k2 = z * 0.135f;
            br_xf g = f;
            g.a *= k2; g.b *= k2; g.c *= k2; g.d *= k2;
            if (kind & BR_FLIP)
                g.b = -g.b, g.d = -g.d;
            br_shape(&g, THUMB, N2(THUMB), 0.8f * w, id + 11u);
            br_shape(&g, MITT, N2(MITT), 0.9f * w, id + 12u);
            br_seg(&g, 7.0f, -4.0f, 14.0f, -4.0f, 0.8f);
            br_seg(&g, 7.0f, 0.5f, 15.0f, 0.5f, 0.8f);
            br_seg(&g, 7.0f, 5.0f, 13.0f, 5.0f, 0.8f);
        }
    }
}

/* ----------------------------------------------------------------- heads --- */
enum { BR_HAT = 1, BR_BALD = 2, BR_CROP = 4, BR_SHUT = 8, BR_GREY = 16, BR_LONG = 32 };
static const int8_t SKULL[] = { -13,-2, -13,-10, -9,-18, 0,-21, 9,-18, 13,-10, 13,-2, 12,8, 6,16, 0,18, -6,16, -12,8 };
static const int8_t BEARD[] = { -14,-3, -14,7, -11,15, -5,21, 0,23, 5,21, 11,15, 14,7, 14,-3, 11,-1, 9,4, 4,4, 0,3, -4,4, -9,4, -11,-1 };
static const int8_t LONGB[] = { -14,-3, -15,8, -13,18, -8,27, -1,33, 5,29, 11,20, 15,8, 14,-3, 11,-1, 9,4, 4,4, 0,3, -4,4, -9,4, -11,-1 };
static const int8_t CROP[] = { -14,-2, -15,-11, -10,-20, 0,-23, 10,-20, 15,-11, 14,-2, 11,-5, 10,-12, 4,-14, -4,-14, -10,-12, -11,-5 };
static const int8_t FELT[] = { -19,-7, -14,-13, -14,-21, -10,-29, -3,-33, 5,-38, 11,-37, 9,-31, 13,-22, 14,-13, 19,-8, 9,-6, 0,-5, -9,-5 };
static const int8_t EAR[] = { -13,-6, -17,-7, -18,-2, -16,3, -13,2 };
static const int8_t NOSE[] = { -2,-5, -3,1, -4,3, 0,5, 4,3, 3,1 };
static const int8_t LIP[] = { -6,8, -3,10, 0,11, 3,10, 6,8 };
static const int8_t TACHE[] = { -9,10, -7,6, -2,5, 2,5, 7,6, 9,10 };

/* at x, y, k times as large, leaning a (radians, small); look -1..1 turns it, down 0..1 tips it forward */
static void br_head(float x, float y, float k, float a, float look, float down, int is, uint32_t id)
{
    br_xf f, m;
    int i;
    f.a = k; f.b = -k * a; f.c = k * a; f.d = k; f.x = x; f.y = y;
    m = f;                               /* the face goes round with the look; the skull does not */
    m.x += 5.0f * k * look;
    m.y += 4.0f * k * down;
    if (look > -0.7f)
        br_shape(&f, EAR, N2(EAR), 1.2f, id);
    if (look < 0.7f) {
        br_xf e = f;
        e.a = -e.a; e.c = -e.c;
        br_shape(&e, EAR, N2(EAR), 1.2f, id + 1u);
    }
    br_shape(&f, SKULL, N2(SKULL), 1.4f, id + 2u);
    /* the beard: solid, with scratches let into it, and hairs past its edge */
    {
        br_xf b = f;
        b.x += 2.0f * k * look;
        b.y += 2.5f * k * down;
        if (is & BR_LONG)
            br_curve(&b, LONGB, N2(LONGB), 1, id + 3u);
        else
            br_curve(&b, BEARD, N2(BEARD), 1, id + 3u);
        br_fill(is & BR_GREY ? 0 : br_pen);
        br_stroke(1.0f, id + 3u);
        for (i = 0; i < 15; i++) {
            float u = br_rnd(id, 200u + (uint32_t)i), v = (is & BR_LONG ? 21.0f : 14.0f) + 3.0f * br_rnd(id, 230u + (uint32_t)i) - 8.0f * u * u;
            br_seg(&b, 11.5f * u, v, 14.0f * u, v + 9.5f, 0.9f);
        }
        if (!(is & BR_GREY))
            br_pen = -1;
        for (i = 0; i < (is & BR_GREY ? 26 : 11); i++) {
            float u = br_rnd(id, 260u + (uint32_t)i), v = 9.0f + 5.0f * br_rnd(id, 290u + (uint32_t)i);
            br_seg(&b, 11.0f * u, v, 12.0f * u, v + 4.5f, 0.8f);
        }
        br_pen = -1;
        br_xf q = m;
        br_open(&q, TACHE, N2(TACHE), 0.8f, id + 14u);
        br_open(&q, LIP, N2(LIP), 1.6f, id + 4u);
        br_pen = 255;
    }
    if (is & BR_CROP) {
        br_curve(&f, CROP, N2(CROP), 1, id + 5u);
        br_fill(255);
        br_stroke(1.2f, id + 5u);
        for (i = 0; i < 14; i++) {
            float u = br_rnd(id, 320u + (uint32_t)i);
            br_seg(&f, 12.0f * u, -19.0f + 7.0f * u * u, 13.0f * u + 1.5f, -24.0f + 8.0f * u * u, 0.9f);
        }
        br_pen = -1;
        for (i = 0; i < 9; i++) {
            float u = br_rnd(id, 350u + (uint32_t)i);
            br_seg(&f, 10.0f * u, -16.0f + 3.0f * u * u, 11.0f * u + 2.0f, -20.0f + 5.0f * u * u, 0.8f);
        }
        br_pen = 255;
    } else if (is & BR_BALD) {
        br_seg(&f, 5.0f, -17.0f, 9.0f, -13.0f, 1.0f);
        for (i = 0; i < 10; i++)
            br_seg(&f, (i & 1 ? 12.5f : -12.5f), -9.0f + (float)(i / 2) * 1.6f, (i & 1 ? 11.0f : -11.0f), -7.5f + (float)(i / 2) * 1.6f, 0.9f);
    }
    /* brows, eyes, nose */
    br_seg(&m, -3.0f, -7.4f + 1.2f * down, -9.0f, -6.2f, 1.9f);
    br_seg(&m, 3.0f, -7.4f + 1.2f * down, 9.0f, -6.2f, 1.9f);
    if (is & BR_SHUT) {
        br_seg(&m, -8.0f, -2.2f, -4.0f, -1.6f, 1.0f);
        br_seg(&m, 8.0f, -2.2f, 4.0f, -1.6f, 1.0f);
    } else {
        br_seg(&m, -7.0f, -2.6f, -5.0f, -2.6f, 2.0f);
        br_seg(&m, 7.0f, -2.6f, 5.0f, -2.6f, 2.0f);
    }
    br_open(&m, NOSE, N2(NOSE), 1.1f, id + 6u);
    if (is & BR_HAT) {                   /* a felt hat, as one wears in there */
        br_shape(&f, FELT, N2(FELT), 1.5f, id + 7u);
        br_seg(&f, 6.0f, -35.0f, 2.0f, -26.0f, 1.0f);
        br_seg(&f, 2.0f, -26.0f, 1.0f, -12.0f, 0.8f);
        for (i = 0; i < 9; i++)
            br_seg(&f, -12.0f + 3.0f * (float)i, -11.5f, -10.6f + 3.0f * (float)i, -11.2f, 0.8f);
    }
}

/* ---------------------------------------------------------------- bodies --- */
static const int8_t CHEST[] = { -11,-66, -20,-61, -33,-55, -36,-44, -32,-34, -33,-24, -37,-13, -35,-2, -22,6, 0,9, 22,6, 35,-2, 37,-13, 33,-24, 32,-34, 36,-44, 33,-55, 20,-61, 11,-66 };
static const int8_t PEC[] = { -29,-41, -26,-34, -17,-31, -8,-33, -2,-39 };
static const int8_t BELLY[] = { -27,-9, -20,-1, -8,3, 4,3, 18,0, 27,-9 };
static const int8_t COLLAR[] = { -20,-57, -12,-53, -5,-52 };
static const int8_t NAVEL[] = { -3,-9, 0,-7, 3,-9 };

static void br_front(const br_xf *f, float belly, uint32_t id)
{
    br_xf m = *f, b = *f;
    m.a = -m.a; m.c = -m.c;
    b.y += belly;
    br_shape(f, CHEST, N2(CHEST), 1.5f, id);
    br_open(f, PEC, N2(PEC), 1.2f, id + 1u);
    br_open(&m, PEC, N2(PEC), 1.2f, id + 2u);
    br_open(f, COLLAR, N2(COLLAR), 0.9f, id + 3u);
    br_open(&m, COLLAR, N2(COLLAR), 0.9f, id + 4u);
    br_open(&b, BELLY, N2(BELLY), 1.2f, id + 5u);
    br_open(&b, NAVEL, N2(NAVEL), 1.4f, id + 6u);
    br_seg(f, -18.0f, -36.5f, -15.0f, -36.0f, 2.0f);
    br_seg(f, 18.0f, -36.5f, 15.0f, -36.0f, 2.0f);
    br_hair(f, -11.0f, -40.0f, 10.0f, 7.0f, 17, 2.0f, 3.2f, -1.0f, 0.8f, id + 7u);
    br_hair(f, 11.0f, -40.0f, 10.0f, 7.0f, 17, -2.0f, 3.2f, -1.0f, 0.8f, id + 8u);
    br_hair(&b, 0.0f, -20.0f, 4.0f, 12.0f, 15, 0.0f, 3.4f, 1.5f, 0.8f, id + 9u);
    br_hair(&b, 0.0f, -6.0f, 13.0f, 6.0f, 14, 0.0f, 3.0f, 2.0f, 0.8f, id + 10u);
}

static const int8_t LAP[] = { -35,-5, -45,6, -48,20, -46,38, -44,48, -30,51, -15,47, 0,45, 15,47, 30,51, 44,48, 46,38, 48,20, 45,6, 35,-5, 18,2, 0,4, -18,2 };
static const int8_t BAND1[] = { -45,36, -30,39, -15,36, 0,34, 15,36, 30,39, 45,36 };
static const int8_t BAND2[] = { -45,41, -30,44, -15,41, 0,39, 15,41, 30,44, 45,41 };
static const int8_t KNEE1[] = { -40,16, -33,11, -24,13, -19,20 };      /* the cloth pulled over a knee, and hanging between them */
static const int8_t KNEE2[] = { -17,14, -9,21, 1,23, 12,20, 18,13 };
static const int8_t KNEE3[] = { -14,24, -5,29, 6,29, 14,25 };
static const int8_t TUCK[] = { 13,0, 20,-6, 28,-3, 27,8, 18,11 };
static const int8_t WAIST[] = { -39,3, -20,9, 0,11, 14,10 };
static const int8_t FOOT[] = { -8,-5, -10,3, -12,9, -6,12, 4,12, 9,9, 8,2, 7,-5 };

static void br_lap(const br_xf *f, float tap, uint32_t id)       /* shins, feet, and the towel over the knees */
{
    static const br_fat SHIN = { 11.5f, 12.0f, 11.0f, 9.0f, 6.5f };
    float k = f->d;
    int i;
    for (i = 0; i < 2; i++) {
        float s = i ? 1.0f : -1.0f, up = i ? tap : 0.0f;
        br_pt a = br_at(f, s * 29.0f, 22.0f), b = br_at(f, s * 30.0f, 38.0f), c = br_at(f, s * 27.0f, 68.0f - up);
        br_fat r = SHIN;
        br_xf g = *f;
        r.s *= k; r.u *= k; r.e *= k; r.f *= k; r.w *= k;
        br_limb(a, b, c, &r, 1.4f, BR_FOOT, id + 20u * (uint32_t)i);
        g.x = c.x; g.y = c.y;
        if (i)
            g.a = -g.a;
        br_shape(&g, FOOT, N2(FOOT), 1.3f, id + 3u + (uint32_t)i);
        br_seg(&g, -8.0f, 7.0f, -8.0f, 11.0f, 0.8f);
        br_seg(&g, -4.0f, 8.0f, -4.0f, 12.0f, 0.8f);
        br_seg(&g, 0.0f, 8.0f, 0.0f, 12.0f, 0.8f);
    }
    br_shape(f, LAP, N2(LAP), 1.6f, id + 5u);
    br_open(f, BAND1, N2(BAND1), 1.8f, id + 6u);
    br_open(f, BAND2, N2(BAND2), 1.0f, id + 7u);
    br_open(f, KNEE1, N2(KNEE1), 1.0f, id + 8u);
    br_open(f, KNEE2, N2(KNEE2), 1.0f, id + 9u);
    br_open(f, KNEE3, N2(KNEE3), 0.9f, id + 10u);
    {
        br_xf m = *f;
        m.a = -m.a; m.c = -m.c;
        br_open(&m, KNEE1, N2(KNEE1), 1.0f, id + 11u);
    }
    br_shape(f, TUCK, N2(TUCK), 1.1f, id + 12u);
}

static const int8_t SKIRT[] = { -35,-6, -38,10, -37,32, -36,52, -18,55, 0,53, 18,56, 35,52, 37,32, 38,10, 35,-6, 18,1, 0,3, -18,1 };
static const int8_t WRAP[] = { 20,8, 15,20, 11,36, 13,54 };
static const int8_t FOLD1[] = { 10,10, -6,17, -30,19 };                /* folds, from where it is tucked */
static const int8_t FOLD2[] = { 12,14, -2,28, -14,34 };
static const int8_t FOLD3[] = { 22,12, 27,24, 26,34 };
static const int8_t BAND3[] = { -37,40, -18,43, 0,41, 18,44, 36,40 };
static const int8_t BAND4[] = { -37,45, -18,48, 0,46, 18,49, 36,45 };

static void br_skirt(const br_xf *f, uint32_t id)        /* the towel of one who stands */
{
    static const br_fat SHIN = { 10.0f, 10.0f, 9.0f, 8.0f, 6.0f };
    int i;
    for (i = -1; i <= 1; i += 2)
        br_limb(br_at(f, 17.0f * (float)i, 44.0f), br_at(f, 18.0f * (float)i, 56.0f), br_at(f, 18.5f * (float)i, 78.0f), &SHIN, 1.3f, BR_FOOT, id + 30u + (uint32_t)i);
    br_shape(f, SKIRT, N2(SKIRT), 1.6f, id);
    br_open(f, WRAP, N2(WRAP), 1.3f, id + 1u);
    br_open(f, FOLD1, N2(FOLD1), 1.0f, id + 2u);
    br_open(f, FOLD2, N2(FOLD2), 1.0f, id + 3u);
    br_open(f, FOLD3, N2(FOLD3), 0.9f, id + 4u);
    br_open(f, BAND3, N2(BAND3), 1.8f, id + 5u);
    br_open(f, BAND4, N2(BAND4), 1.0f, id + 6u);
    br_shape(f, TUCK, N2(TUCK), 1.1f, id + 7u);
}

static const int8_t BACK[] = { -11,-68, -21,-62, -37,-55, -41,-42, -36,-28, -35,-16, -39,-6, -36,4, -18,9, 0,10, 18,9, 36,4, 39,-6, 35,-16, 36,-28, 41,-42, 37,-55, 21,-62, 11,-68 };
static const int8_t SPINE[] = { 0,-56, 1,-40, -1,-22, 0,-4 };
static const int8_t BLADE[] = { -26,-50, -17,-46, -13,-37, -17,-29 };
static const int8_t ROLL[] = { -36,-14, -27,-11, -20,-12 };
static const int8_t NAPE[] = { -13,-4, -14,-12, -10,-19, 0,-22, 10,-19, 14,-12, 13,-4, 11,2, 7,6, 0,8, -7,6, -11,2 };

static br_xf br_put(float x, float y, float k, float a)
{
    br_xf f;
    f.a = k; f.b = -a * k; f.c = a * k; f.d = k; f.x = x; f.y = y;
    return f;
}

/* a head from behind, turned a little: solid hair, both ears, some beard past the jaw */
static void br_nape(float x, float y, float k, float a, uint32_t id)
{
    static const int8_t JAW[] = { -11,0, -16,6, -18,14, -14,19, -8,16, -6,6 };
    static const int8_t NECK[] = { -10,2, -11,12, -17,22, 17,22, 12,12, 11,2 };
    br_xf f = br_put(x, y, k, a), e;
    int i;
    br_curve(&f, JAW, N2(JAW), 1, id);
    br_fill(255);
    br_stroke(1.1f, id);
    br_curve(&f, NECK, N2(NECK), 1, id + 1u);
    br_fill(0);
    br_seg(&f, -10.0f, 5.0f, -12.0f, 15.0f, 1.5f);
    br_seg(&f, 11.0f, 3.0f, 13.0f, 15.0f, 1.5f);
    br_seg(&f, -6.0f, 13.5f, 6.0f, 13.0f, 1.0f);
    br_curve(&f, NAPE, N2(NAPE), 1, id + 4u);
    br_fill(255);
    br_stroke(1.2f, id + 4u);
    for (i = 0; i < 20; i++) {
        float u = br_rnd(id, 20u + (uint32_t)i);
        br_seg(&f, 9.0f * u, 6.0f - 3.0f * u * u, 9.0f * u, 10.5f - 4.0f * u * u, 0.8f);
    }
    br_pen = -1;
    for (i = 0; i < 20; i++) {
        float u = br_rnd(id, 60u + (uint32_t)i), v = br_rnd(id, 90u + (uint32_t)i);
        br_seg(&f, 11.0f * u, -8.0f + 9.0f * v, 12.5f * u, -3.5f + 9.0f * v, 0.8f);
    }
    br_pen = 255;
    e = f;
    br_shape(&e, EAR, N2(EAR), 1.3f, id + 2u);
    e.a = -e.a; e.c = -e.c;
    br_shape(&e, EAR, N2(EAR), 1.3f, id + 3u);
}

/* ----------------------------------------------------------------- room --- */
static void br_wall(void)                /* tiles, by hand: no line is quite straight */
{
    int i;
    br_pt a, b;
    br_pen = 100;
    for (i = (int)(br_ceil * (1.0f / 17.0f)); i <= 9; i++) {
        float y = 6.0f + 17.0f * (float)i;
        a.x = 26.0f; a.y = y + br_rnd(1u, (uint32_t)i);
        b.x = 120.0f; b.y = y + 1.2f * br_rnd(2u, (uint32_t)i);
        br_line(a, b, 1.0f, 0.8f);
        a = b;
        b.x = 214.0f; b.y = y + br_rnd(3u, (uint32_t)i);
        br_line(a, b, 0.8f, 1.0f);
        a.x = -2.0f; a.y = 84.0f + (y - 84.0f) * 1.32f;
        b.x = 26.0f; b.y = y;
        br_line(a, b, 1.0f, 0.8f);
        a.x = 242.0f;
        b.x = 214.0f;
        br_line(a, b, 1.0f, 0.8f);
    }
    for (i = 0; i <= 11; i++) {
        a.x = 26.0f + 17.1f * (float)i; a.y = br_ceil - 2.0f;
        b.x = a.x + 1.3f * br_rnd(4u, (uint32_t)i); b.y = 160.0f;
        br_line(a, b, 0.9f, 0.9f);
    }
    for (i = 0; i < 2; i++) {
        a.x = b.x = i ? 14.0f : 3.0f;
        a.y = br_ceil - 2.0f; b.y = 180.0f;
        br_line(a, b, 0.9f, 0.9f);
        a.x = b.x = 240.0f - a.x;
        br_line(a, b, 0.9f, 0.9f);
    }
    if (br.glint > 0.05f) {              /* a tick: one wet tile */
        a.x = 26.0f + 17.1f * (float)br.gx + 4.0f; a.y = 6.0f + 17.0f * (float)br.gy + 12.0f;
        b.x = a.x + 8.0f; b.y = a.y - 8.0f;
        br_pen = (int32_t)(255.0f * p_clamp(br.glint, 0.0f, 1.0f));
        br_line(a, b, 1.2f, 1.2f);
        a.x += 5.0f; b.x += 3.0f; b.y += 3.0f;
        br_line(a, b, 1.0f, 1.0f);
    }
    br_pen = 255;
}

/* the sixteen things, over their keys. How low each one hangs: a longer pipe is a lower one */
static const uint8_t BR_LOW[BR_KEYS] = { 66, 60, 62, 72, 56, 74, 68, 62, 57, 52, 58, 56, 64, 62, 52, 50 };

static void br_rect(float x0, float y0, float x1, float y1, float w)
{
    br_pt a, b, c, d;
    a.x = x0; a.y = y0; b.x = x1; b.y = y0 + 0.6f; c.x = x1 - 0.4f; c.y = y1; d.x = x0 + 0.3f; d.y = y1 - 0.4f;
    br_p[0] = a; br_p[1] = b; br_p[2] = c; br_p[3] = d;
    br_n = 4;
    br_fill(0);
    br_line(a, b, w, w); br_line(b, c, w, w); br_line(c, d, w, w); br_line(d, a, w, w);
}

static void br_thing(int k, float g, uint32_t t)
{
    float x = 7.5f + 15.0f * (float)k, low = (float)BR_LOW[k], sw = 5.5f * g, w = 1.2f + 0.7f * g, y;
    float dx = sw * 0.5f * p_sin(t * 77777777u + (uint32_t)k * 0x30000000u);
    int i;
    br_pt a, b;
    br_pen = 180 + (int32_t)(75.0f * g);
    br_hot = (int32_t)(255.0f * g);
    if (BR_KIND[k] == BR_PIPE) {         /* a string of a pipe: it stands still at its brackets */
        float turn = p_sin(t * (900001u + 70000u * (uint32_t)k) * 97u);
        uint32_t per = (uint32_t)((float)(k & 1 ? 3 : 2) * 2147483648.0f / low);
        float l0 = 0.0f, l1;
        br_rect(x - 3.5f, br_ceil - 4.0f, x + 3.5f, low, 0.1f);
        for (y = br_ceil; y < low; y += 4.0f) {
            float y1 = y + 4.0f > low ? low : y + 4.0f;
            l1 = sw * turn * p_sin((uint32_t)(int32_t)y1 * per);
            a.x = x - 3.2f + l0; a.y = y; b.x = x - 3.2f + l1; b.y = y1;
            br_line(a, b, w, w);
            a.x += 6.4f; b.x += 6.4f;
            br_line(a, b, w, w);
            l0 = l1;
        }
        for (i = 1 + (int)(br_ceil * (k & 1 ? 3.0f : 2.0f) / low); i <= (k & 1 ? 3 : 2); i++) {
            y = low * (float)i / (float)(k & 1 ? 3 : 2);
            br_rect(x - 5.0f, y - 3.5f, x + 5.0f, y, 1.1f);
        }
    } else if (BR_KIND[k] == BR_DUCT) {
        x += dx;
        for (y = -6.0f + 18.0f * (float)(int)(br_ceil * (1.0f / 18.0f)); y < low; y += 18.0f) {
            float y1 = y + 17.0f > low ? low : y + 17.0f;
            br_rect(x - 6.0f - 0.3f * br_abs(dx), y, x + 6.0f + 0.3f * br_abs(dx), y1, w);
            a.x = x - 4.0f; a.y = y + 3.5f; b.x = x - 3.4f; b.y = y + 3.5f;
            br_line(a, b, 1.0f, 1.0f);
            a.x = x + 3.4f; b.x = x + 4.0f;
            br_line(a, b, 1.0f, 1.0f);
        }
    } else {                             /* a sheet on two screws, with its slats */
        a.x = x - 4.0f; a.y = br_ceil - 2.0f; b.x = x - 4.0f + dx; b.y = 22.0f;
        br_line(a, b, 1.0f, 1.0f);
        a.x += 8.0f; b.x += 8.0f;
        br_line(a, b, 1.0f, 1.0f);
        br_rect(x - 6.0f + dx, 22.0f, x + 6.0f + dx, low, w);
        for (y = 27.0f; y < low - 3.0f; y += 5.0f) {
            a.x = x - 3.5f + dx; a.y = y; b.x = x + 3.5f + dx; b.y = y + 0.4f;
            br_line(a, b, 1.0f, 1.0f);
        }
    }
    br_pen = 255;
    br_hot = 0;
}

static void br_bench(float y, float x0, float x1, float deep, int slats, uint32_t id)     /* planks seen from a little above */
{
    int i;
    br_pt a, b;
    br_rect(x0, y - deep, x1, y + 9.0f, 1.3f);
    br_pen = 190;
    for (i = 1; i <= slats; i++) {
        a.x = x0 + 1.0f; b.x = x1 - 1.0f;
        a.y = y - deep + deep * (float)i / (float)slats;
        b.y = a.y + 0.5f * br_rnd(id, (uint32_t)i);
        br_line(a, b, 1.0f, 1.0f);
    }
    br_pen = 110;
    for (i = 0; i < 16; i++) {           /* the grain */
        a.x = br_mix(x0 + 4.0f, x1 - 20.0f, 0.5f + 0.5f * br_rnd(id + 1u, (uint32_t)i));
        a.y = y + 4.5f + 3.0f * br_rnd(id + 2u, (uint32_t)i);
        b.x = a.x + 9.0f + 6.0f * br_rnd(id + 3u, (uint32_t)i); b.y = a.y;
        br_line(a, b, 0.8f, 0.6f);
    }
    br_pen = 255;
}

/* an arm of a bear: at rest its hand is at (rx, ry); with r up to 1 it is on the thing over key k */
static void br_arm(br_pt s, float k, float rx, float ry, float l1, float l2, float side, float r, int key, const br_fat *fat, int kind, uint32_t id)
{
    br_pt h, e;
    br_fat q = *fat;
    float tx = 7.5f + 15.0f * (float)key, ty = (float)BR_LOW[key] - 6.0f;
    h.x = br_mix(rx, tx, r);
    h.y = br_mix(ry, ty, r) - 0.0f;
    q.s *= k; q.u *= k; q.e *= k; q.f *= k; q.w *= k;
    e = br_bend(s, &h, l1 * k, l2 * k, side);
    br_limb(s, e, h, &q, 1.5f, kind | BR_OPEN, id);
}

static const br_fat ARM = { 10.5f, 10.0f, 8.0f, 8.5f, 5.0f };

static void br_steam(uint32_t t, float much)      /* curls, going up; each clears a little room for itself first */
{
    int i, j, pass;
    for (i = 0; i < 9; i++) {
        float x0 = 14.0f + 26.5f * (float)i + 8.0f * br_rnd(500u, (uint32_t)i), here = much * 1.6f - 0.16f * (float)((i * 5) % 9);
        float y0 = 262.0f - (float)((t / 14u + (uint32_t)i * 97u) % 330u);
        here = p_clamp(here, 0.0f, 1.0f);
        if (here < 0.05f)
            continue;
        for (pass = 0; pass < 2; pass++) {
            br_pt a, b;
            a.x = x0; a.y = y0;
            br_pen = pass ? (int32_t)(70.0f + 185.0f * here) : -1;
            for (j = 0; j < 15; j++) {
                float w = (float)(j < 7 ? j : 14 - j) * 0.26f * (0.5f + 0.5f * here);
                b.y = y0 - 4.5f * (float)j;
                b.x = x0 + (1.5f + 0.55f * (float)j) * p_sin((uint32_t)j * 380000000u + (uint32_t)i * 900000000u + t * 500000u);
                if (j)
                    br_line(a, b, pass ? w : w + 2.6f * here, pass ? w : w + 2.6f * here);
                a = b;
            }
        }
    }
    br_pen = 255;
}

static void br_init(void)                /* where each one's hand would go first */
{
    br.key[0] = 1; br.key[1] = 6; br.key[2] = 11; br.key[3] = 14;
}

/* what the sounds did since the last frame */
static void br_listen(const br_see *s, uint32_t t)
{
    static const uint8_t WHO[BR_KEYS] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3 };
    float dt = (float)(int32_t)(t - br.clock) * 0.001f, ring = 0.0f, fall;
    int k, i;
    dt = p_clamp(dt, 0.0f, 0.1f);
    br.clock = t;
    if (s->kick > br.k_was + 0.15f || s->foot > 0.5f)
        br_ink_seed++;
    if (s->tick > br.t_was + 0.08f) {
        br.gx = (int16_t)(br_hash(t, 5u) % 11u);
        br.gy = (int16_t)(br_hash(t, 6u) % 5u);
    }
    br.glint = s->cut ? 0.0f : s->tick;
    if (s->drip > br.d_was + 0.1f && br.dy <= 0.0f) {
        br.dx = (int16_t)(7 + 15 * (5 + (int)(br_hash(t, 7u) % 7u)));
        br.dy = (float)BR_LOW[br.dx / 15];
        br.dv = 60.0f;
    }
    if (br.dy > 0.0f) {
        br.dv += 700.0f * dt;
        br.dy += br.dv * dt;
        br.dy = br.dy > 260.0f ? 0.0f : br.dy;
    }
    br.k_was = s->kick; br.t_was = s->tick; br.d_was = s->drip;
    if (s->backs != br.backs) {
        br.backs = s->backs;
        br.steam = 1.0f;
    }
    br.steam -= br.steam * dt * 0.28f;
    fall = 1.0f - 5.0f * dt;
    fall = fall < 0.0f ? 0.0f : fall;
    for (i = 0; i < 4; i++) {
        br.reach[i] *= fall;
        br.wake[i] += ((s->cut && s->heat * 4.6f > (float)((i + 3) % 4) + 0.5f ? 1.0f : 0.0f) - br.wake[i]) * p_clamp(6.0f * dt, 0.0f, 1.0f);
    }
    for (k = 0; k < BR_KEYS; k++) {
        i = WHO[k];
        if (s->g[k] > br.was[k] + 0.06f || (s->g[k] > 0.25f && br.key[i] == k))
            if (s->g[k] >= br.reach[i] || br.key[i] == k) {
                br.key[i] = (int8_t)k;
                br.reach[i] = p_clamp(1.6f * s->g[k], br.reach[i], 1.0f);
            }
        br.was[k] = s->g[k];
        ring = s->g[k] > ring ? s->g[k] : ring;
    }
    br.wob = 0.9f * ring + 0.5f * s->foot;
}

static float br_ease(float x) { return x * x * (3.0f - 2.0f * x); }

/* both arms of bear who, who sits or stands at f: shoulders at (-+sx, sy) of his, hands at rest at (lx, ly) and (rx, ry). The one on
 * the side of what rings goes up to it, and falls as it rings out; awake in the dark, it is half way there */
static void br_arms(const br_xf *f, int who, float sx, float sy, float len, float lx, float ly, float rx, float ry, uint32_t id)
{
    int side, key = br.key[who], up = 7.5f + 15.0f * (float)key <= f->x ? 0 : 1;
    for (side = 0; side < 2; side++) {
        float r = side == up ? br_ease(p_clamp(br.reach[who] + 0.38f * br.wake[who], 0.0f, 1.0f)) : 0.0f, out = side ? 1.0f : -1.0f;
        br_arm(br_at(f, out * sx, sy), f->d, side ? rx : lx, side ? ry : ly, len, 0.94f * len, -out, r, key, &ARM, side ? BR_FLIP : 0, id + 50u * (uint32_t)side);
    }
}

static float br_up(int who, const br_see *s) { return 6.5f * s->foot * br.wake[who]; }    /* they stomp: a jump, as loud as it is */

static void br_far_row(const br_see *s, uint32_t t)
{
    float nod = 4.6f * s->kick, sway = s->bass, up, w, slow = p_sin(t * 900000u), breath = p_sin(t * 610000u + 0x50000000u);
    br_xf f;
    /* one asleep on the top bench, chin on his chest; the cut wakes him */
    w = br.wake[2];
    up = br_up(2, s);
    f = br_put(180.0f, 156.0f - up, 0.82f, 0.03f);
    br_lap(&f, 0.0f, 3000u);
    br_front(&f, 1.0f * nod + 1.3f * breath, 3100u);
    br_head(180.0f + 4.0f * (1.0f - w) + sway, 92.0f - up + 0.8f * nod + (1.5f + breath) * (1.0f - w), 0.88f, 0.22f * (1.0f - w), 0.45f - 0.7f * w, 1.0f - w,
            BR_CROP | (w > 0.5f ? 0 : BR_SHUT), 3200u);
    br_arms(&f, 2, 33.0f, -47.0f, 31.0f, 160.0f, 150.0f - up, 202.0f, 152.0f - up, 3300u);
    /* one on his feet, looking over at the others */
    up = br_up(0, s);
    f = br_put(40.0f + 1.6f * sway, 148.0f - up + 0.4f * nod, 0.88f, -0.03f - 0.02f * sway);
    br_skirt(&f, 1000u);
    br_front(&f, 1.0f * nod + 0.8f * slow, 1100u);
    br_head(38.0f + 2.4f * sway, 84.0f - up + nod, 0.92f, -0.05f, 0.7f, 0.2f, BR_BALD | BR_LONG, 1200u);
    br_arms(&f, 0, 33.0f, -48.0f, 32.0f, 7.0f, 146.0f - up, 62.0f, 148.0f - up, 1300u);
}

static void br_near_row(const br_see *s, uint32_t t)
{
    float nod = 5.0f * s->kick, sway = s->bass, up = br_up(1, s), slow = p_sin(t * 760000u);
    br_xf f;
    /* the big one, in the middle: a felt hat, hands on his knees, a foot that keeps time */
    f = br_put(116.0f, 174.0f - up, 1.0f, 0.0f);
    br_lap(&f, 5.0f * s->kick, 2000u);
    br_front(&f, 1.6f * nod + 0.9f * slow, 2100u);
    br_head(116.0f + 1.5f * sway, 98.0f - up + 1.2f * nod, 1.06f, 0.015f * sway, -0.25f, 0.3f * s->kick, BR_HAT, 2200u);
    br_arms(&f, 1, 34.0f, -48.0f, 33.0f, 86.0f, 190.0f - up, 146.0f, 190.0f - up, 2300u);
    /* and one with his back to us, nearest */
    up = br_up(3, s);
    f = br_put(206.0f + 1.4f * sway, 212.0f - up + 0.5f * nod, 0.94f, 0.03f * sway);
    br_arms(&f, 3, 37.0f, -46.0f, 36.0f, 170.0f, 214.0f - up, 243.0f, 214.0f - up, 4300u);
    br_shape(&f, BACK, N2(BACK), 1.6f, 4000u);
    br_skirt(&f, 4100u);
    br_open(&f, SPINE, N2(SPINE), 1.2f, 4001u);
    br_open(&f, BLADE, N2(BLADE), 1.1f, 4002u);
    br_open(&f, ROLL, N2(ROLL), 1.0f, 4003u);
    br_hair(&f, -22.0f, -54.0f, 12.0f, 6.0f, 20, -1.5f, 3.0f, 1.0f, 0.8f, 4004u);
    br_hair(&f, 22.0f, -54.0f, 12.0f, 6.0f, 20, 1.5f, 3.0f, 1.0f, 0.8f, 4005u);
    br_hair(&f, 0.0f, -14.0f, 13.0f, 8.0f, 24, 0.0f, 3.2f, 3.0f, 0.8f, 4006u);
    f.a = -f.a; f.c = -f.c;
    br_open(&f, BLADE, N2(BLADE), 1.1f, 4007u);
    br_open(&f, ROLL, N2(ROLL), 1.0f, 4008u);
    br_nape(206.0f + 2.4f * sway, 138.0f - up + nod, 0.98f, 0.02f * sway, 4200u);
}

/* a door in the wall, on the right: what light there is outside, and they sit against it */
static void br_door(float open)
{
    float x = 236.0f - 92.0f * open, y = 38.0f;
    br_pt a, b;
    if (open < 0.03f)
        return;
    br_p[0].x = x; br_p[0].y = y; br_p[1].x = 241.0f; br_p[1].y = y - 3.0f; br_p[2].x = 241.0f; br_p[2].y = 160.0f; br_p[3].x = x; br_p[3].y = 160.0f;
    br_n = 4;
    br_fill((int32_t)(70.0f + 60.0f * open) | (int32_t)(40.0f + 70.0f * open) << 8);
    a.x = b.x = x; a.y = y; b.y = 160.0f;
    br_line(a, b, 2.0f, 2.0f);
    b.x = 241.0f; b.y = y - 3.0f;
    br_line(a, b, 2.0f, 2.0f);
}

/* it runs down them and off them: slowly, then all at once */
static void br_sweat(uint32_t t, float much)
{
    int i, n = (int)(40.0f * much + 0.5f);
    br_hot = 110;
    for (i = 0; i < n; i++) {
        uint32_t per = 2600u + (br_hash(600u, (uint32_t)i) & 2047u), at = t + (br_hash(601u, (uint32_t)i) & 8191u), turn = at / per;
        float u = (float)(at % per) / (float)per, l = 3.0f + 9.0f * u * much;
        br_pt a, b;
        a.x = b.x = 120.0f + 116.0f * br_rnd(602u + (uint32_t)i, turn);
        b.y = 120.0f + 50.0f * br_rnd(603u + (uint32_t)i, turn) + 24.0f * u + 110.0f * u * u * u;
        a.y = b.y - l;
        br_line(a, b, 0.5f, 2.2f);
    }
    br_hot = 0;
}

/* a bucket and its ladle, on the near bench */
static void br_bucket(void)
{
    static const int8_t PAIL[] = { -13,-12, -11,10, 0,13, 11,10, 13,-12, 0,-9 };
    static const int8_t BRIM[] = { -13,-12, 0,-16, 13,-12, 0,-9 };
    static const int8_t LADLE[] = { 3,-12, 9,-24, 17,-35 };
    br_xf f = br_put(26.0f, 206.0f, 1.0f, 0.0f);
    int i;
    br_shape(&f, PAIL, N2(PAIL), 1.5f, 5000u);
    for (i = -2; i <= 2; i++)
        br_seg(&f, 5.0f * (float)i, -10.0f + 0.5f * (float)(i * i), 4.3f * (float)i, 11.0f, 0.8f);
    br_seg(&f, -12.0f, 0.0f, 12.0f, 1.0f, 1.8f);
    br_shape(&f, BRIM, N2(BRIM), 1.2f, 5001u);
    br_open(&f, LADLE, N2(LADLE), 2.2f, 5002u);
}

/* how lit each of the sixteen's columns is, 0..256, and one past either end: by the lamp, and by what rings over it */
static void br_light(const br_see *s, float *col)
{
    float dark = s->cut ? 0.40f + 0.25f * s->heat : 0.74f + 0.26f * p_clamp(s->lamp, 0.0f, 1.0f);
    int k, i;
    for (k = 0; k < BR_KEYS; k++) {
        float v = 0.0f;
        for (i = 0; i < BR_KEYS; i++)
            v += s->g[i] / (1.0f + 0.9f * (float)((i - k) * (i - k)));
        col[k + 1] = 256.0f * p_clamp(dark + 0.6f * v, 0.0f, 1.0f);
    }
    col[0] = col[1];
    col[BR_KEYS + 1] = col[BR_KEYS];
}

static void br_all(const br_see *s, uint32_t t)     /* the room and who is in it, back to front */
{
    int k;
    br_wall();
    br_door(s->door);
    for (k = 0; k < BR_KEYS; k++)
        if (s->things >> k & 1u)
            br_thing(k, s->g[k], t);
    br_bench(158.0f, -4.0f, 244.0f, 12.0f, 3, 71u);
    br_far_row(s, t);
    br_bench(218.0f, -4.0f, 244.0f, 10.0f, 2, 72u);
    br_bucket();
    br_near_row(s, t);
    if (br.dy > 0.0f) {
        br_pt a, c;
        a.x = c.x = (float)br.dx; a.y = br.dy - 6.0f; c.y = br.dy;
        br_line(a, c, 0.6f, 3.0f);
    }
    br_sweat(t, s->sweat);
    br_steam(t, 0.12f + 0.75f * s->drone * (s->cut ? 0.0f : 1.0f) + 0.45f * (s->cut ? s->heat : 0.0f) + 1.2f * br.steam);
}

#ifdef BR_LIST
static int br_tell(const br_see *s, uint32_t t, float ceil)     /* into br_list; how many floats of it */
{
    br_listed = 0;
    br_ceil = ceil;
    br_light(s, br_lit);
    br_all(s, t);
    return br_listed;
}
#else
/* the room's rows from y0 on, into the first h rows of a canvas 240 wide that is all 0 there. (br_listen first, once a frame) */
static void br_draw(const br_see *s, uint32_t t, int32_t h, int32_t y0)
{
    float col[BR_KEYS + 2];
    uint16_t lit[240];
    int32_t x, y, k, r = s->ink >> 11, g = s->ink >> 5 & 63, b = s->ink & 31;
    br_h = h;
    br_y0 = y0;
    br_all(s, t);
    br_light(s, col);
    for (x = 0; x < 240; x++) {
        k = (x + 7) / 15;
        *(volatile uint16_t *)&lit[x] = (uint16_t)br_mix(col[k], col[k + 1], (float)((x + 7) % 15) * (1.0f / 15.0f));
    }
    for (y = 0; y < h; y++) {
        uint16_t *px = cv_px + y * 240;
        for (x = 0; x < 240; x++) {
            uint32_t p = px[x], v = p & 255u, q, w;
            if (!p)                      /* most of it is black */
                continue;
            q = v * lit[x] >> 8;
            w = (p >> 8) * v >> 8;       /* white where it is hot */
            {
                uint32_t rr = (uint32_t)r * q >> 8, gg = (uint32_t)g * q >> 8, bb = (uint32_t)b * q >> 8;
                rr += (31u - rr) * w >> 8; gg += (63u - gg) * w >> 8; bb += (31u - bb) * w >> 8;
                p = rr << 11 | gg << 5 | bb;
            }
            px[x] = (uint16_t)(p << 8 | p >> 8);
        }
    }
}
#endif
