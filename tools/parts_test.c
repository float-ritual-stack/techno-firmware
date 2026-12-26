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
#include "k_cuts.h"
#include "k_phrase.h"
#include "k_room.h"

#ifdef PARTS_OBJ
/* the object nm -u reads: every part used once, compiled as the device would (no main, nothing from libc or libm) */
static float echo_mem[22050];
float parts_obj(uint32_t n);
static float room_mem[KR_SPACE_FLOATS + KR_LOW_FLOATS];
float kit_obj(int cut, uint32_t n, float *l, float *r);
float kit_obj(int cut, uint32_t n, float *l, float *r)      /* any cut, any phrase, the room */
{
    static k_state s;
    static k_space sp;
    static k_lowroom lo;
    const k_voice *v = &K_VOICE[K_CUT[cut].voice];
    float p[K_PROPS], wet[K_TICK];
    k_env e = { 0, 0, 1.0f, 0.0f, 0 };
    k_hit h;
    k_how w;
    k_read_t o;
    int i;
    for (i = 0; i < K_PROPS; i++)
        p[i] = (float)K_CUT[cut].v[i];
    w.turn = w.loop = 0;
    w.trim = 0.0f;
    w.add = w.cut = 0;
    k_read(&K_PHRASE[k_phrase_first(K_CUT[cut].lane)], &w, n, &o);
    k_space_init(&sp, room_mem);
    k_space_set(&sp, 9000.0f, 0.5f, 1700.0f, 2000.0f, 1700.0f);
    k_lowroom_init(&lo, room_mem + KR_SPACE_FLOATS);
    k_lowroom_run(&lo, l, wet);
    e.floor = l;
    e.wet = wet;
    e.open = 1.0f;
    e.bright = 0.0f;
    h.vel = 1.0f;
    h.hz = 43.65f * k_semis((float)o.note);
    h.len = 5000.0f;
    h.col = h.slide = h.accent = 0;
    h.n = n;
    v->strike(&s, p, &e, &h);
    v->run(&s, p, &e, l, r, K_TICK);
    k_space_run(&sp, l, r, l, r, 0.5f, 0.5f, K_TICK);
    return l[0];
}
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
#include <string.h>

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

/* half a second and more of voice v, three hits, with the props p. What it plays goes to buf; out: its energy in four bands */
static int kit_play(const k_voice *v, const float *p, double *band, float *peak)
{
    static float r[N], fl[N];
    static k_state s;
    static const float G[3] = { 0.02f, 0.12f, 0.5f };
    k_env e = { fl, fl, 1.0f, 0.3f };
    float z[3] = { 0 };
    int i, k;
    memset(&s, 0, sizeof s);
    for (i = 0; i < N; i++) {
        buf[i] = r[i] = 0.0f;
        fl[i] = 0.4f * sinf((float)i * 0.0066f) * expf(-(float)(i % 11025) * 0.0004f);
    }
    for (k = 0; k < 5; k++)
        band[k] = 0.0;
    for (i = 0; i + 32 <= N; i += 32) {
        if (i % 10016 == 0 && i < 40000) {
            k_hit h = { i ? 0.8f : 1.1f, i > 20000 ? 65.4f : 43.65f, 6000.0f, (uint8_t)(i / 1000 % 16), i > 20000, i == 0, (uint32_t)i };
            v->strike(&s, p, &e, &h);
        }
        e.floor = e.wet = fl + i;
        v->run(&s, p, &e, buf + i, r + i, 32);
    }
    *peak = 0.0f;
    for (i = 0; i < N; i++) {
        float x = buf[i], b;
        if (!isfinite(x) || !isfinite(r[i]))
            return 0;
        *peak = fmaxf(*peak, fmaxf(fabsf(x), fabsf(r[i])));
        band[4] += (x - r[i]) * (x - r[i]);
        for (k = 0; k < 3; k++) {
            b = z[k];
            z[k] += (x - z[k]) * G[k];
            b = k ? z[k] - z[k - 1] : z[k];
            band[k] += b * b;
        }
        band[3] += (x - z[2]) * (x - z[2]);
    }
    return 1;
}

static void kit(void)
{
    static float was[N];
    char t[160];
    int c, i, k, m, fin = 1, dead = 0, bad = 0, all, left;
    float pk, p[K_PROPS];
    double a[5];
    for (c = 0; c < K_CUTS; c++) {       /* every cut, each of its props at both ends */
        const k_voice *v = &K_VOICE[K_CUT[c].voice];
        for (i = -1; i < 2 * K_PROPS; i++) {
            for (k = 0; k < K_PROPS; k++) {
                p[k] = (float)K_CUT[c].v[k];
                bad += K_CUT[c].v[k] < v->prop[k].lo || K_CUT[c].v[k] > v->prop[k].hi;
            }
            if (i >= 0)
                p[i / 2] = (float)(i & 1 ? v->prop[i / 2].hi : v->prop[i / 2].lo);
            if (!kit_play(v, p, a, &pk) || pk > 60.0f) {
                printf("       %s, %s at its %s: peak %.1f\n", K_CUT[c].name, i < 0 ? "" : v->prop[i / 2].label, i & 1 ? "top" : "bottom", (double)pk);
                fin = 0;
            }
            if (i < 0 && pk < 0.02f) {
                printf("       %s is silent\n", K_CUT[c].name);
                fin = 0;
            }
        }
    }
    snprintf(t, sizeof t, "the kit: %d cuts, every prop at both its ends: finite, none silent as it was made", K_CUTS);
    ok(fin, t);
    ok(!bad, "every cut's numbers are inside their props' ranges");
    for (c = 0; c < KV_N; c++)           /* no prop is a dead one: in some cut, or half way up, its two ends differ */
        for (i = 0; i < K_PROPS; i++) {
            double most = 0.0;
            for (m = -1; m < K_CUTS; m++) {
                double d = 0.0, e = 1e-6;
                if (m >= 0 && K_CUT[m].voice != c)
                    continue;
                for (k = 0; k < K_PROPS; k++)
                    p[k] = m < 0 ? 0.5f * (float)(K_VOICE[c].prop[k].lo + K_VOICE[c].prop[k].hi) : (float)K_CUT[m].v[k];
                p[i] = K_VOICE[c].prop[i].lo;
                kit_play(&K_VOICE[c], p, a, &pk);
                memcpy(was, buf, sizeof was);
                p[i] = K_VOICE[c].prop[i].hi;
                kit_play(&K_VOICE[c], p, a, &pk);
                for (k = 0; k < N; k++) {
                    d += (double)(buf[k] - was[k]) * (buf[k] - was[k]);
                    e += (double)buf[k] * buf[k] + (double)was[k] * was[k];
                    if (k % 441 == 440) {    /* 10 ms at a time: a click is short */
                        most = fmax(most, d / e);
                        d = 0.0;
                        e = 1e-6;
                    }
                }
            }
            if (most < 0.01) {
                printf("       %s: %s does nothing (%.4f)\n", K_VOICE[c].name, K_VOICE[c].prop[i].label, most);
                dead++;
            }
        }
    ok(!dead, "every prop of every voice is heard somewhere");
    all = left = 0;
    for (c = fin = 0; c < K_PHRASES; c++) {
        k_how h = { 0, 0, 0.0f, 0, 0 };
        k_read_t o;
        int hits = 0, less = 0;   /* (one with a single hit keeps it: so it is all of them together that must lose some) */
        for (i = 0; i < 32; i++) {
            h.trim = 0.0f;
            k_read(&K_PHRASE[c], &h, (uint32_t)i, &o);
            hits += o.c != '.';
            h.trim = 0.6f;
            k_read(&K_PHRASE[c], &h, (uint32_t)i, &o);
            less += o.c != '.';
        }
        all += hits; left += less;
        fin += !hits || !less || less > hits || K_PHRASE[c].nn < 1 || K_PHRASE[c].nn > 8;
    }
    snprintf(t, sizeof t, "%d phrases: each plays, and trimmed it plays less, not nothing", K_PHRASES);
    ok(!fin && left < all, t);
}

int main(void)
{
    float pk;
    int i;
    char t[160];
    kit();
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
