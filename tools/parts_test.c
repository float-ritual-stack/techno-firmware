/* SPDX-License-Identifier: MPL-2.0 */
/* parts/ under test (make parts-check): every part compiles with the core's warnings as errors, links nothing (the
 * object half: parts_obj below, nm -u), and runs a second (or ten, for the slow ones) finite and in range. What it
 * cannot say: whether any of it sounds good. Nobody here has heard them; they are not compared sample for sample with
 * the archive's engine they came from. */
#include "p_math.h"
#include "p_rng.h"
#include "p_lfo.h"
#include "p_filter.h"
#include "p_kick.h"
#include "p_sub.h"
#include "p_hats.h"
#include "p_echo.h"

#ifdef PARTS_OBJ
/* the object nm -u reads: every part used once, compiled as the device would (no main, nothing from libc or libm) */
static float echo_mem[22050];
float parts_obj(uint32_t n);
float parts_obj(uint32_t n)
{
    static p_kick k;                     /* static: a local's = {0} may become a memset, and there is no libc */
    static p_sub s;
    static p_hband_k hk;
    static p_hband hb;
    static p_hat h;
    static p_echo e;
    static p_lfo l;
    static p_rng r;
    static p_svf f;
    static p_svf_k fk;
    static p_dc dc;
    float acc = 0.0f;
    uint32_t i;
    p_rng_seed(&r, 1);
    p_kick_lowblow(&k, 1.0f);
    p_sub_lowblow(&s);
    p_sub_duck(&s, 1.0f);
    p_hband_set(&hk, 0.5f, 0.5f, 0.5f);
    p_hat_strike(&h, &hk, 1.0f, 0.03f, 0);
    p_echo_init(&e, echo_mem, 22050);
    p_echo_set(&e, 8000, 0.5f, 3000.0f);
    p_lfo_period(&l, 30.0f, P_SR / 32.0f);
    p_svf_set(&fk, 1000.0f, 2.0f);
    for (i = 0; i < n; i++) {
        float x = p_kick_run(&k) + p_sub_run(&s) + p_hband_run(&hb, &hk, p_hat_src(&h)) + p_rndf(&r) * 0.0f;
        x += p_echo_run(&e, x);
        x = p_dc_run(&dc, p_svf_run(&f, &fk, x).lp);
        p_lfo_tick(&l);
        acc += p_soft(x) * (1.0f + 0.1f * p_lfo_sin(&l)) + p_note_hz(28) * 0.0f + p_exp2(0.5f) * 0.0f;
    }
    return acc;
}
#else
#include <math.h>
#include <stdio.h>

static int fails;
static void ok(int c, const char *what)
{
    printf("  %s %s\n", c ? "ok  " : "FAIL", what);
    fails += !c;
}

static int finite_in(const float *x, int n, float lim, float *peak)
{
    int i;
    *peak = 0.0f;
    for (i = 0; i < n; i++) {
        if (!isfinite(x[i]) || fabsf(x[i]) > lim)
            return 0;
        if (fabsf(x[i]) > *peak)
            *peak = fabsf(x[i]);
    }
    return 1;
}

#define N 44100
static float buf[N * 10];
static float echo_mem[44100];

int main(void)
{
    float pk;
    int i;
    char t[160];
    {   /* the math against libm */
        float e1 = 0.0f, e2 = 0.0f, e3 = 0.0f;
        for (i = 0; i < 4096; i++) {
            uint32_t ph = (uint32_t)i * 1048576u;
            float x = -8.0f + 16.0f * (float)i / 4096.0f, d;
            d = fabsf(p_sin(ph) - sinf(6.2831853f * (float)ph / 4294967296.0f));
            e1 = d > e1 ? d : e1;
            d = fabsf(p_exp2(x) / exp2f(x) - 1.0f);
            e2 = d > e2 ? d : e2;
            d = fabsf(p_soft(x) - tanhf(x));
            e3 = d > e3 ? d : e3;
        }
        snprintf(t, sizeof t, "p_sin within %.1e of sin (-%.0f dB), p_exp2 within %.1e (relative) of 2^x, p_soft within %.3f of tanh",
                 e1, -20.0f * log10f(e1), e2, e3);
        ok(e1 < 2e-4f && e2 < 1e-3f && e3 < 0.03f, t);   /* the archive's polynomials, as they were */
        ok(fabsf(p_note_hz(28) - 41.2034f) < 0.01f && fabsf(p_note_hz(69) - 440.0f) < 0.01f, "p_note_hz: E1 is 41.2 Hz, A4 440");
        ok(p_inc(1e12f) == 2147483520u && p_inc(-1.0f) == 0u && p_inc(NAN) == 0u, "p_inc never overflows, a NaN is 0");
    }
    {   /* the rng: never stuck, spread */
        p_rng r;
        float s = 0.0f;
        uint32_t z = 1;
        p_rng_seed(&r, 0);
        for (i = 0; i < 100000; i++)
            s += p_rndf(&r);
        ok(r.s != 0 && fabsf(s / 100000.0f - 0.5f) < 0.01f, "p_rnd from seed 0: never stuck, mean 0.5");
        for (i = 0; i < N; i++)
            buf[i] = p_noise(&z);
        ok(finite_in(buf, N, 1.0f, &pk), "p_noise in -1..1");
    }
    {   /* LOW BLOW's kick: falls to some 38 Hz */
        p_kick k = {0};
        int zc = 0;
        p_kick_lowblow(&k, 1.0f);
        for (i = 0; i < N; i++)
            buf[i] = p_kick_run(&k);
        for (i = 2205; i < 11025; i++)  /* 50..250 ms: the body, its sine near the bottom */
            zc += (buf[i - 1] < 0.0f) != (buf[i] < 0.0f);
        snprintf(t, sizeof t, "p_kick_lowblow: finite, some %.1f Hz in its body (50..250 ms), silent by 1 s", zc * 2.5f);
        ok(finite_in(buf, N, 1.0f, &pk) && zc >= 14 && zc <= 16 && fabsf(buf[N - 1]) < 1e-4f, t);
        printf("       (its peak %.2f: the soft clip's)\n", pk);
    }
    {   /* LOW BLOW's sub: 41 Hz, ducked by a kick and back */
        p_sub s = {0};
        float a0 = 0.0f, a1 = 0.0f;
        int zc = 0;
        p_sub_lowblow(&s);
        for (i = 0; i < N; i++)
            buf[i] = p_sub_run(&s);
        for (i = 1; i < N; i++)
            zc += (buf[i - 1] < 0.0f) != (buf[i] < 0.0f);
        p_sub_duck(&s, 1.0f);
        for (i = 0; i < N; i++) {
            float y = p_sub_run(&s);
            if (i > 2205 && i < 4410) a0 = fabsf(y) > a0 ? fabsf(y) : a0;
            if (i > 39690) a1 = fabsf(y) > a1 ? fabsf(y) : a1;
        }
        snprintf(t, sizeof t, "p_sub_lowblow: %.1f Hz; ducked to %.2f 50..100 ms after a kick, back to %.2f by 0.9 s", zc / 2.0f, a0, a1);
        ok(zc >= 81 && zc <= 84 && a0 < 0.5f && a1 > 0.9f, t);
        finite_in(buf, N, 2.0f, &pk);
        printf("       (its peak %.2f)\n", pk);
    }
    {   /* the hats' band at its corners: finite, bounded, the band shuts the bottom */
        int c, bad = 0;
        float lo_e = 0.0f, tot = 0.0f, top = 0.0f;
        for (c = 0; c < 27; c++) {
            p_hband_k hk;
            p_hband hb = {{0}};
            p_hat h = {0};
            float tu = (float)(c % 3) * 0.5f, to = (float)(c / 3 % 3) * 0.5f, ai = (float)(c / 9) * 0.5f;
            p_hband_set(&hk, tu, to, ai);
            p_hat_strike(&h, &hk, 1.0f, 0.2f, c & 1);
            for (i = 0; i < N; i++)
                buf[i] = p_hband_run(&hb, &hk, p_hat_src(&h));
            bad += !finite_in(buf, N, 8.0f, &pk);
            top = pk > top ? pk : top;
        }
        {
            p_hband_k hk;
            p_hband hb = {{0}};
            p_op lp = {0};
            uint32_t z = 5;
            p_hband_set(&hk, 0.5f, 0.5f, 0.5f);
            for (i = 0; i < N; i++) {
                float y = p_hband_run(&hb, &hk, p_noise(&z)), l = p_op_lp(&lp, p_op_coef(500.0f), y);
                lo_e += l * l;
                tot += y * y;
            }
        }
        snprintf(t, sizeof t, "p_hband: 27 corners of TUNE, TONE, AIR (noise and metal) finite, peak %.2f at vel 1 (scale it); "
                 "under 500 Hz %.0f dB of the whole", top, 10.0f * log10f(lo_e / tot));
        ok(!bad && lo_e / tot < 0.01f, t);
    }
    {   /* the echo: repeats where it was told, decaying, finite at the most feedback */
        p_echo e;
        int first = -1;
        p_echo_init(&e, echo_mem, 44100);
        p_echo_set(&e, 11025, 0.95f, 5000.0f);
        for (i = 0; i < N * 10; i++) {
            buf[i] = p_echo_run(&e, i == 0 ? 1.0f : 0.0f);
            if (first < 0 && fabsf(buf[i]) > 0.5f)
                first = i;
        }
        snprintf(t, sizeof t, "p_echo: the first repeat at %d samples (11025 asked), finite and bounded for 10 s at feedback 0.95", first);
        ok(first == 11025 && finite_in(buf, N * 10, 1.01f, &pk), t);
        {
            p_kick k = {0};
            p_kick_strike(&k, 1.0f, 200.0f, 40.0f, 1e-6f, 1e-7f, 2.0f, 1.0f);   /* times under a sample: p_fall gives 0 */
            for (i = 0; i < 100; i++)
                buf[i] = p_kick_run(&k);
            ok(finite_in(buf, 100, 1.0f, &pk), "p_fall under a sample: a kick that is over at once, finite");
        }
    }
    {   /* the svf and the dc blocker at their edges */
        p_svf f = {0};
        p_svf_k k;
        p_dc dc = {0};
        uint32_t z = 9;
        float m = 0.0f;
        p_svf_set(&k, 30000.0f, 20.0f);
        for (i = 0; i < N; i++)
            buf[i] = p_svf_run(&f, &k, p_noise(&z)).bp;
        ok(finite_in(buf, N, 100.0f, &pk), "p_svf: a corner past Nyquist and Q 20 stays finite");
        for (i = 0; i < N; i++)
            m = p_dc_run(&dc, 0.5f);
        ok(fabsf(m) < 1e-3f, "p_dc: a constant 0.5 is gone within a second");
    }
    {   /* the lfo: integer phase, a 30 s period ticked every 32 samples */
        p_lfo l = {0};
        uint32_t half = 0;
        p_lfo_period(&l, 30.0f, P_SR / 32.0f);
        for (i = 0; i < 30 * 44100 / 32; i++) {
            p_lfo_tick(&l);
            if (i == 15 * 44100 / 32)
                half = l.ph;
        }
        snprintf(t, sizeof t, "p_lfo: half a turn in 15 s (%.4f), the whole in 30 s (%.4f off)", half / 4294967296.0,
                 (double)(int32_t)l.ph / 4294967296.0);
        ok(fabs(half / 4294967296.0 - 0.5) < 0.001 && fabs((double)(int32_t)l.ph / 4294967296.0) < 0.001, t);
    }
    printf("%s\n", fails ? "parts: FAILED" : "parts: ok (measured, not heard)");
    return fails != 0;
}
#endif
