/* SPDX-License-Identifier: MPL-2.0 */
/* The kit's page (kit/page.html): the same parts/k_*.h the FM-1 runs, for a browser. Six lanes, one cut in each, one clock.
 * Built by tools/kit_page.py: as wasm for the page, and with KIT_TABLES as a program that prints the tables the page shows. */
#include "k_cuts.h"
#include "k_phrase.h"
#include "k_room.h"

#ifdef KIT_TABLES
#include <stdio.h>
int main(void)
{
    static const char *const LANE[KL_N] = { "FLOOR", "LOW", "DUST", "VOICE", "METAL", "AIR" };
    int i, k;
    printf("{\"lanes\":[");
    for (i = 0; i < KL_N; i++) printf("%s\"%s\"", i ? "," : "", LANE[i]);
    printf("],\"chords\":[");
    for (i = 0; i < KS_CHORDS; i++) printf("%s\"%s\"", i ? "," : "", KS_NAME[i]);
    printf("],\"things\":[");
    for (i = 0; i < 16; i++) printf("%s\"%s\"", i ? "," : "", KT_THE[i].name);
    printf("],\"voices\":[");
    for (i = 0; i < KV_N; i++) {
        printf("%s{\"name\":\"%s\",\"about\":\"%s\",\"prop\":[", i ? "," : "", K_VOICE[i].name, K_VOICE[i].about);
        for (k = 0; k < K_PROPS; k++) {
            const k_prop *q = &K_VOICE[i].prop[k];
            printf("%s[\"%s\",\"%s\",%d,%d,%d,\"%s\"]", k ? "," : "", q->label, q->unit, q->lo, q->hi, q->dec, q->say);
        }
        printf("]}");
    }
    printf("],\"cuts\":[");
    for (i = 0; i < K_CUTS; i++) {
        const k_cut *c = &K_CUT[i];
        printf("%s{\"name\":\"%s\",\"from\":\"%s\",\"voice\":%d,\"lane\":%d,\"rgb\":[%d,%d,%d],\"db\":%d,\"v\":[", i ? "," : "", c->name, c->from, c->voice, c->lane, c->r, c->g, c->b, c->db);
        for (k = 0; k < K_PROPS; k++) printf("%s%d", k ? "," : "", c->v[k]);
        printf("]}");
    }
    printf("],\"phrases\":[");
    for (i = 0; i < K_PHRASES; i++)
        printf("%s{\"name\":\"%s\",\"grid\":\"%s\",\"lane\":%d}", i ? "," : "", K_PHRASE[i].name, K_PHRASE[i].grid, K_PHRASE[i].lane);
    puts("]}");
    return 0;
}
#else
#define OUT(name) __attribute__((export_name(#name)))
#define RGB(r, g, b) (((uint32_t)(r) & 255u) | ((uint32_t)(g) & 255u) << 8 | ((uint32_t)(b) & 255u) << 16)
#define PW 160
#define PH 64
static uint32_t px[PW * PH];
static void cv_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t c)
{
    int32_t i, j;
    for (j = y < 0 ? 0 : y; j < y + h && j < PH; j++)
        for (i = x < 0 ? 0 : x; i < x + w && i < PW; i++)
            px[j * PW + i] = 0xFF000000u | c;
}
#define uint16_t uint32_t                /* (k_look's colours are the screen's 16 bits; here they are 32) */
#include "k_look.h"
#undef uint16_t

void *memset(void *p, int c, unsigned long n) { unsigned char *b = p; while (n--) *b++ = (unsigned char)c; return p; }

static struct { k_state s; float v[K_PROPS], g, lev, amp; int cut, phrase, next, on, step; k_how how; uint32_t n; } lane[KL_N];
static k_space sp;
static k_lowroom lo;
static float mem[KR_SPACE_FLOATS + KR_LOW_FLOATS], out[2 * 128], fb[K_TICK], wet[K_TICK], due, step_n = 5400.0f, room = 0.35f, duck;
static uint32_t g16, pos;
static float tick[2 * K_TICK];

OUT(px_at) uint32_t *px_at(void) { return px; }
OUT(out_at) float *out_at(void) { return out; }
OUT(start) void start(void)
{
    int l;
    k_space_init(&sp, mem);
    k_lowroom_init(&lo, mem + KR_SPACE_FLOATS);
    for (l = 0; l < KL_N; l++) lane[l].cut = lane[l].next = -1;
    pos = K_TICK;
}
OUT(cut) void cut(int l, int c) { lane[l].next = c; lane[l].on = c >= 0; }
OUT(prop) void prop(int l, int i, float v) { lane[l].v[i] = v; }
OUT(phrase) void phrase(int l, int p, int turn, int loop, float trim) { lane[l].phrase = p; lane[l].how.turn = turn; lane[l].how.loop = loop; lane[l].how.trim = trim; }
OUT(space) void space(float bpm, float r) { step_n = P_SR * 15.0f / bpm; room = r; k_space_set(&sp, 3.0f * step_n, 0.5f, 1700.0f, 2600.0f, 1700.0f); }
OUT(level) float level(int l) { return lane[l].lev; }
OUT(where) int where(void) { return (int)((g16 - 1u) & 15u); }

static void make(void)
{
    float tl[K_TICK], tr[K_TICK], ml[K_TICK], mr[K_TICK], ein[K_TICK], rin[K_TICK], top, x;
    uint32_t i;
    int l, hit = 0;
    k_env e;
    if (due < 1.0f) { hit = 1; due += step_n; }   /* (the page's clock is a tick coarse, 0.7 ms) */
    due -= (float)K_TICK;
    for (i = 0; i < K_TICK; i++) fb[i] = ml[i] = mr[i] = ein[i] = rin[i] = 0.0f;
    e.floor = fb; e.wet = wet; e.open = 1.0f; e.bright = p_sin(g16 * 0x00800000u);
    for (l = 0; l < KL_N; l++) {
        if (lane[l].next != lane[l].cut) {       /* faded out, then the other */
            lane[l].amp -= 0.2f;
            if (lane[l].amp <= 0.0f || lane[l].cut < 0) {
                unsigned char *b = (unsigned char *)&lane[l].s;
                for (i = 0; i < sizeof lane[l].s; i++) b[i] = 0;
                lane[l].cut = lane[l].next;
                lane[l].amp = 1.0f;
                lane[l].g = lane[l].cut < 0 ? 0.0f : k_gain(0.1f * (float)K_CUT[lane[l].cut].db) * (l ? 1.6f : 1.3f);
            }
        }
        top = 0.0f;
        if (lane[l].cut >= 0) {
            const k_voice *v = &K_VOICE[K_CUT[lane[l].cut].voice];
            k_read_t o;
            for (i = 0; i < K_TICK; i++) tl[i] = tr[i] = 0.0f;
            if (hit && lane[l].next == lane[l].cut) {
                k_read(&K_PHRASE[lane[l].phrase], &lane[l].how, g16, &o);
                if (o.c != '.') {
                    k_hit h = { o.c == 'X' ? 1.15f : o.c == 'o' ? 0.5f : 1.0f, 43.6535f * k_semis(l ? (float)o.note : 0.0f), (float)o.hold * step_n + 300.0f, (uint8_t)(g16 & 15u), o.c == '~', o.c == 'X', lane[l].n++ };
                    v->strike(&lane[l].s, lane[l].v, &e, &h);
                    if (!l) duck = 1.0f;
                }
            }
            v->run(&lane[l].s, lane[l].v, &e, tl, tr, K_TICK);
            for (i = 0; i < K_TICK; i++) {
                float g = lane[l].g * lane[l].amp * (l ? 1.0f - 0.3f * duck : 1.0f);
                tl[i] *= g; tr[i] *= g;
                x = k_abs(tl[i]) > k_abs(tr[i]) ? k_abs(tl[i]) : k_abs(tr[i]);
                top = x > top ? x : top;
                ml[i] += tl[i]; mr[i] += tr[i];
                if (!l) fb[i] = 0.5f * (tl[i] + tr[i]);
                x = 0.5f * (tl[i] + tr[i]) * (l > 1 ? 1.0f : l ? 0.15f : 0.1f);
                ein[i] += 0.4f * x; rin[i] += 0.35f * x;
            }
        }
        top *= l == 0 ? 1.3f : l == 1 ? 1.6f : l == 2 ? 6.0f : 4.0f;
        lane[l].lev = top > lane[l].lev ? (top > 1.0f ? 1.0f : top) : lane[l].lev * 0.985f;
        if (!l) k_lowroom_run(&lo, fb, wet);
    }
    duck *= 0.9949f;
    if (hit) g16++;
    k_space_run(&sp, ein, rin, ml, mr, 0.5f * room, 0.9f * room, K_TICK);
    for (i = 0; i < K_TICK; i++) { tick[2 * i] = p_soft(1.1f * ml[i]); tick[2 * i + 1] = p_soft(1.1f * mr[i]); }
}
OUT(run) void run(void)                 /* 128 frames, left then right */
{
    int i;
    for (i = 0; i < 128; i++) {
        if (pos >= K_TICK) { make(); pos = 0; }
        out[i] = tick[2 * pos]; out[128 + i] = tick[2 * pos + 1];
        pos++;
    }
}
/* a cut's picture: w by h, its phrase's cells, the one at `at` as loud as lit */
OUT(draw) void draw(int c, int p, int w, int h, int at, float lit, uint32_t ms)
{
    const k_cut *k = &K_CUT[c];
    k_how how = { 0, 0, 0.0f, 0, 0 };
    k_read_t o;
    k_cell q;
    int i, n = w / 16, any = 0;
    float bg = 0.09f + 0.22f * lit * lit;
    cv_rect(0, 0, PW, PH, 0);
    cv_rect(0, 0, w, h, RGB((float)k->r * bg, (float)k->g * bg, (float)k->b * bg));
    for (i = 0; i < 16; i++) {
        k_read(&K_PHRASE[p], &how, (uint32_t)i, &o);
        if (o.c == '.') continue;
        q.x = i * n; q.y = 3; q.h = h - 6;
        q.w = n * (o.hold > 1 ? (o.hold > 16 - i ? 16 - i : o.hold) : 1);
        q.lit = at >= i && at < i + 1 + (o.hold > 1 ? o.hold : 0) ? lit : 0.0f;
        q.weight = o.c == 'X' ? 1.0f : o.c == 'o' ? 0.0f : 0.5f;
        q.dim = 1.0f; q.r = k->r; q.g = k->g; q.b = k->b;
        q.seed = (uint32_t)(c * 16 + i); q.ms = ms;
        k_look(k->look, &q);
        any = 1;
    }
    (void)any;
}
#endif
