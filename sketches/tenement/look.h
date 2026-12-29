/* SPDX-License-Identifier: MPL-2.0 */
/* What a sound's dials do to the pictures, as the phone page has it (pocket/tenement/look.js), with what a screen of 240 pixels can show of it:
 *   TONE: its color, a little round the wheel either way   PUSH: how thick its lines are   LEVEL: how strong it is
 *   LFO: DEPTH breaks its lines, RATE is how fast the gaps go along   ENVELOPE: how long a hit stays on the edge of its cell
 * app.c calls looks() once a picture; whose(l) says whose the next things are, whose(-1) nobody's; of_scene() (world.h) and curve() follow it. */
#ifndef TN_LOOK_H
#define TN_LOOK_H

typedef struct { float tone, push, level, depth, went, hit, was, stays, m[9]; } tn_look;
static tn_look looks_[KL_N];
static const tn_look *own_;
static uint32_t looked;

static void whose(int l) { own_ = l < 0 ? 0 : &looks_[l]; }

static float part_of(int l, int to)      /* a role of the one that plays there, 0..1 between its ends as they are heard */
{
    const tn_sound *s = tn_heard(&core, l);
    int r = tn_role(engine_of(s), to), lo, hi;
    float v, w;
    r = r < 0 ? -1 - r : r;
    tn_ends(s, r, &lo, &hi);
    if (hi <= lo)
        return 0.5f;
    v = p_clamp((core.b.lane[l].v[r] - (float)lo) / (float)(hi - lo), 0.0f, 1.0f);
    w = hi - lo > 400 ? p_sqrt(p_sqrt(v)) : v;   /* a wide one goes by its size, as the ear does */
    return w >= 0.0f && w <= 1.0f ? w : 0.5f;    /* (what is no number is the middle) */
}

static void looks(void)
{
    uint32_t now = plat_ms();
    float dt = p_clamp((float)(int32_t)(now - looked) * 0.001f, 0.0f, 0.2f), k = looked ? p_clamp(5.0f * dt, 0.0f, 1.0f) : 1.0f;
    int l;
    looked = now | 1u;
    for (l = 0; l < KL_N; l++) {
        tn_look *q = &looks_[l];
        const tn_sound *s = tn_heard(&core, l);
        float lit = lit_of(l), a, c, z;
        q->tone += k * (part_of(l, TO_TONE) - q->tone);
        q->push += k * (part_of(l, TO_PUSH) - q->push);
        q->level += k * (p_clamp((float)s->level * (1.0f / 70.0f), 0.0f, 1.0f) - q->level);
        q->depth += k * (0.01f * (float)s->lfo.depth - q->depth);
        q->went += dt * (30.0f - 2.0f * (float)s->lfo.rate);
        q->went = q->went > 4096.0f ? q->went - 4096.0f : q->went;   /* (a whole number of gaps) */
        if (lit > q->was + 0.12f)
            q->hit = 1.0f;
        else
            q->hit *= 1.0f - p_clamp(dt / (0.08f + (s->env.floor < 100 ? 0.0005f * (float)(s->env.hold + s->env.fade) : 0.0f)), 0.0f, 1.0f);
        q->was = lit;
        a = 0.17f * (q->tone - 0.5f);    /* turns: some 30 degrees either way, by a wheel that keeps how bright it is */
        a = a < 0.0f ? a + 1.0f : a;
        z = p_sin((uint32_t)(a * 4294967040.0f));
        a = a + 0.25f >= 1.0f ? a - 0.75f : a + 0.25f;
        c = p_sin((uint32_t)(a * 4294967040.0f));
        q->m[0] = 0.213f + 0.787f * c - 0.213f * z; q->m[1] = 0.715f - 0.715f * c - 0.715f * z; q->m[2] = 0.072f - 0.072f * c + 0.928f * z;
        q->m[3] = 0.213f - 0.213f * c + 0.143f * z; q->m[4] = 0.715f + 0.285f * c + 0.140f * z; q->m[5] = 0.072f - 0.072f * c - 0.283f * z;
        q->m[6] = 0.213f - 0.213f * c - 0.787f * z; q->m[7] = 0.715f - 0.715f * c + 0.715f * z; q->m[8] = 0.072f + 0.928f * c + 0.072f * z;
    }
}

static void dyed(const tn_look *q, const uint8_t *h, uint8_t *to)
{
    int i;
    for (i = 0; i < 3; i++)
        to[i] = (uint8_t)p_clamp(q->m[3 * i] * (float)h[0] + q->m[3 * i + 1] * (float)h[1] + q->m[3 * i + 2] * (float)h[2], 0.0f, 255.0f);
}

/* is this far along a line in one of its gaps? They are 16 pixels apart, and as wide as the LFO is deep */
static int broken(float along)
{
    if (!own_ || own_->depth < 0.04f)
        return 0;
    return (((int32_t)(along - own_->went + 8192.0f)) & 15) < (int32_t)(9.0f * own_->depth + 0.5f);
}
static int thick(int w) { return own_ && own_->push > 0.72f ? w + 1 : w; }

/* the same for a cell of the kit's own (k_look.h): slits that go across it, and its edge, which the hit stays on */
static void slits(int l, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t ground)
{
    int32_t i;
    whose(l);
    if (own_->depth >= 0.04f)
        for (i = 0; i < w; i++)
            if (broken((float)i))
                cv_rect(x + i, y, 1, h, ground);
    whose(-1);
}
static void edge_of(int l, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    if (looks_[l].hit < 0.06f)
        return;
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}
#endif
