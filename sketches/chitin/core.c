/* SPDX-License-Identifier: MPL-2.0 */
/* CHITIN's sound core. See core.h and parts/p_chitin.h. */
#include "core.h"

const char *const SK_KNOB[] = { "SHELL", "CRAWL", "LEASH", "THREAT" };
const float SK_DEF[] = { 0.55f, 0.35f, 0.7f, 0.35f };
/* the knobs, to the voice's: K3 is LEASH; SWARM, which it took the place of, stays where it stood (0.4: three limbs) */
static const int KMAP[SK_NK] = { CHITIN_SHELL, CHITIN_CRAWL, CHITIN_LEASH, CHITIN_THREAT };
#define CH_SWARM 0.4f

#define PR_TICK 64u                      /* PRESENCE is sent every 64 samples (the voice smooths it) */

/* the next glide: near (0.7 .. 1) and away (0.15 .. 0.45) in turn, over 14 .. 34 s, a rest of 3 .. 10 s after */
static void pr_next(sk_core *c)
{
    c->pr_a = c->pr;
    c->pr_near = !c->pr_near;
    c->pr_b = c->pr_near ? 0.7f + 0.3f * p_rndf(&c->pw) : 0.15f + 0.3f * p_rndf(&c->pw);
    c->pr_len = (uint32_t)((14.0f + 20.0f * p_rndf(&c->pw)) * P_SR / (float)PR_TICK);
    c->pr_rest = (uint32_t)((3.0f + 7.0f * p_rndf(&c->pw)) * P_SR / (float)PR_TICK);
    c->pr_i = 0;
}

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    int k;
    sk_zero(c, sizeof *c);
    chitin_init(&c->ch, seed, mem);
    c->kick.nz = seed ^ 0x1234567u;
    p_sub_lowblow(&c->sub);
    c->len16 = (uint32_t)(SK_SR * 60.0f / 122.0f / 4.0f + 0.5f);   /* 5422 */
    c->swing = (uint32_t)(0.12f * (float)c->len16);   /* LOW BLOW's swing (56 %): the voice leans as it will there */
    c->n = 0;
    c->step = -1;
    p_rng_seed(&c->pw, seed * 3266489917u ^ 0x7F4A7C15u);
    c->pr = 0.55f;                       /* it begins half out of the dark, coming near */
    c->pr_near = 0;
    pr_next(c);
    c->pr_ct = 0;
    c->g_floor = c->g_chitin = 1.0f;
    chitin_set(&c->ch, CHITIN_PRESENCE, c->pr);
    chitin_set(&c->ch, CHITIN_SWARM, CH_SWARM);
    for (k = 0; k < SK_NK; k++)
        sk_set(c, k, SK_DEF[k]);
}

void sk_set(sk_core *c, int k, float v)
{
    if (k >= 0 && k < SK_NK)
        chitin_set(&c->ch, KMAP[k], v);
}

static void pr_tick(sk_core *c)
{
    if (c->pr_i < c->pr_len) {
        float u = (float)c->pr_i / (float)c->pr_len;
        c->pr = c->pr_a + (c->pr_b - c->pr_a) * u * u * (3.0f - 2.0f * u);
    } else if (c->pr_i >= c->pr_len + c->pr_rest)
        pr_next(c);
    c->pr_i++;
    chitin_set(&c->ch, CHITIN_PRESENCE, c->pr);
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i, done = 0;
    /* in pieces that end where PRESENCE is next sent (every 64 samples, counted in samples): the voice hears it at the
     * same sample in any block size */
    while (done < n) {
        uint32_t m = PR_TICK - c->pr_ct, pos0;
        int step0;
        float *o = lr + 2u * done;
        if (m > n - done)
            m = n - done;
        if (c->pr_ct == 0)
            pr_tick(c);
        c->pr_ct = (c->pr_ct + m) % PR_TICK;
        /* the floor; where its clock stands at the piece's first frame is what the voice is told */
        pos0 = c->step < 0 ? 0 : c->n;
        step0 = c->step < 0 ? 0 : c->n == 0 ? (c->step + 1) & 31 : c->step;   /* n 0: a 16th begins next */
        for (i = 0; i < m; i++) {
            float y;
            if (c->step < 0 || c->n == 0) {
                c->n = 0;
                c->step = (c->step + 1) & 31;   /* two bars: the figure's cell */
                if ((c->step & 3) == 0) {
                    p_kick_lowblow(&c->kick, 1.0f);
                    p_sub_duck(&c->sub, 1.0f);
                }
            }
            if (++c->n >= c->len16)
                c->n = 0;
            y = 0.6f * p_kick_run(&c->kick) + 0.42f * p_sub_run(&c->sub);
            o[2u * i] = o[2u * i + 1u] = c->g_floor * y;
        }
        if (c->g_chitin > 0.0f)          /* the voice, added over the floor at the same clock */
            chitin_render(&c->ch, o, m, c->len16, c->swing, pos0, step0);
        for (i = 0; i < 2u * m; i++)
            o[i] = 0.97f * p_soft(o[i]);
        done += m;
    }
}

int sk_step(const sk_core *c) { return c->step < 0 ? -1 : c->step & 15; }
