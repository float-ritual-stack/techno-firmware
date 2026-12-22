/* SPDX-License-Identifier: MPL-2.0 */
/* ZERO's sound core. See core.h. */
#include "core.h"

const char *const SK_KNOB[] = { "LENGTH" };
const float SK_DEF[] = { 0.3f };

void sk_init(sk_core *c, uint32_t seed, float *mem)
{
    (void)mem;
    sk_zero(c, sizeof *c);
    c->kick.nz = seed;
    c->step = 15;                        /* the first sample begins step 0 */
    c->len16 = (uint32_t)(SK_SR * 60.0f / 122.0f / 4.0f + 0.5f);
    sk_set(c, 0, SK_DEF[0]);
}

/* LENGTH: the body falls to 1/e in 25 ms .. 1.2 s, a doubling and a half every quarter of the knob. Heard at once: the
 * kick that rings takes it too */
void sk_set(sk_core *c, int k, float v)
{
    if (k != 0)
        return;
    c->len_s = 0.025f * p_exp2(5.6f * p_clamp(v, 0.0f, 1.0f));
    c->kick.ad = p_fall(c->len_s);
}

void sk_render(sk_core *c, float *lr, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float y;
        if (c->n == 0) {
            c->step = (c->step + 1) & 15;
            if ((c->step & 3) == 0)      /* every beat */
                p_kick_strike(&c->kick, 1.0f, 196.4f, 38.18f, 0.013f, c->len_s, 2.06f, 1.0f);
        }
        if (++c->n >= c->len16)
            c->n = 0;
        y = 0.7f * p_kick_run(&c->kick);
        lr[2u * i] = lr[2u * i + 1u] = y;
    }
}

int sk_step(const sk_core *c) { return c->step; }
