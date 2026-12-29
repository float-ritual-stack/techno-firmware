/* SPDX-License-Identifier: MPL-2.0 */
/* SCAB for a phone: the core alone, as a small wasm, for worklet.js (its sound) and index.html (its picture before it starts). page/build.sh */
#include "core.h"

#define OUT(n) __attribute__((export_name(#n))) n
static sk_core c;
static float mem[SK_MEM_FLOATS], lr[2 * 128];
static int32_t st[448];
static int16_t v[SK_DEEP];
static uint8_t bar[128];
static sc_op op[80];

float *OUT(pg_init)(uint32_t seed) { int i; sk_init(&c, seed, mem); for (i = 0; i < SK_DEEP; i++) v[i] = c.v[i]; return lr; }
void OUT(pg_render)(uint32_t n) { sk_render(&c, lr, n > 128u ? 128u : n); }
void OUT(pg_do)(int what, int a, int b) { sc_do(&c, what, a, b); if (what == SC_SET && a >= 0 && a < SK_DEEP) v[a] = c.v[a]; }
void OUT(pg_wear)(int k) { int i; sc_wear(v, k); for (i = 0; i < SK_DEEP; i++) sk_deep(&c, i, v[i]); }
void OUT(pg_put)(int p, int x) { sk_deep(&c, p, x); v[p] = c.v[p]; }   /* a dial as it was kept: no hand is on it */
int16_t *OUT(pg_dials)(void) { return v; }
int OUT(pg_lo)(int p) { return SK_PAR[p].lo; }
int OUT(pg_hi)(int p) { return SK_PAR[p].hi; }
const char *OUT(pg_name)(int m) { return sc_name(&c, m & 3); }
const char *OUT(pg_skin)(int k) { return SC_SKIN[k].name; }
uint8_t *OUT(pg_bar)(int m)              /* bar m as it was taught, to keep: 80 loudnesses, 16 notes, 4 tints */
{
    int i;
    for (i = 0; i < 80; i++) bar[i] = c.base[m & 3].v[i / 16][i % 16];
    for (i = 0; i < 16; i++) bar[80 + i] = (uint8_t)c.base[m & 3].note[i];
    for (i = 0; i < 4; i++) bar[96 + i] = (uint8_t)c.base[m & 3].tint[i];
    return bar;
}
void OUT(pg_restore)(int m)              /* and back, from what the page put in pg_bar's place */
{
    sc_bar b;
    int i;
    for (i = 0; i < 80; i++) b.v[i / 16][i % 16] = bar[i] & 3u;
    for (i = 0; i < 16; i++) b.note[i] = (int8_t)bar[80 + i];
    for (i = 0; i < 4; i++) b.tint[i] = (int8_t)bar[96 + i];
    b.from = -1;
    sc_restore(&c, m & 3, &b);
}
/* all the picture needs: step at to left next bars waiting keep, 4 likenesses, then for each of the 80 cells how loud, how loose (thousandths),
 * how long since it sounded, where it is going (a column, or -1), whether something belongs here that is not here; the bass's 16 notes,
 * and how much of each lane is here (thousandths; 0: it sits out) */
int32_t *OUT(pg_state)(void)
{
    int i, n, bars = 0;
    st[0] = sk_step(&c); st[1] = c.at; st[2] = c.to; st[4] = sc_next(&c, &bars); st[5] = bars; st[6] = c.waiting; st[7] = c.keep;
    for (i = 0; i < 4; i++) st[8 + i] = (int32_t)(1000.0f * c.like[i]);
    for (i = 0; i < 80; i++) {
        uint32_t at = c.struck[i / 16][i % 16], age = c.now_n - at;
        st[12 + i] = c.now.v[i / 16][i % 16];
        st[92 + i] = (int32_t)(1000.0f * c.sore[i / 16][i % 16]);
        st[172 + i] = !at || age > 100000u ? 100000 : (int32_t)age;
        st[252 + i] = -1;
        st[332 + i] = 0;
    }
    st[3] = n = sc_plan(&c, c.to, op, 80);
    for (i = 0; i < n; i++) {
        if (op[i].kind == 0) st[252 + 16 * op[i].lane + op[i].from] = op[i].to;
        if (op[i].kind < 2) st[332 + 16 * op[i].lane + op[i].to] = 1;
    }
    for (i = 0; i < 16; i++) st[412 + i] = c.now.note[i];
    for (i = 0; i < SC_LANES; i++) st[428 + i] = (int32_t)(1000.0f * c.rest.g[i]);
    return st;
}
