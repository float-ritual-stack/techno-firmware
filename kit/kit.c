/* SPDX-License-Identifier: MPL-2.0 */
/* The kit's page (kit/page.html): the same parts/k_*.h the FM-1 runs, for a browser. Six lanes, one cut in each, one clock.
 * Built by tools/kit_page.py: as wasm for the page, and with KIT_TABLES as a program that prints the tables the page shows. */
#include "k_play.h"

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

static k_band band;
static float mem[K_BAND_FLOATS], lr[2 * 128], out[2 * 128];

OUT(px_at) uint32_t *px_at(void) { return px; }
OUT(out_at) float *out_at(void) { return out; }
OUT(start) void start(void) { k_band_init(&band, mem); }
OUT(cut) void cut(int l, int c) { k_band_put(&band, l, c, band.lane[l].next_phrase); }
OUT(prop) void prop(int l, int i, float v) { band.lane[l].v[i] = v; }
OUT(phrase) void phrase(int l, int p, int turn, int loop, float trim)
{
    k_lane *k = &band.lane[l];
    k->phrase = k->next_phrase = p; k->how.turn = turn; k->how.loop = loop; k->how.trim = trim;
}
OUT(space) void space(float bpm, float r) { band.bpm = bpm; band.room = r; }
OUT(level) float level(int l) { return band.lane[l].lit; }
OUT(where) int where(void) { return k_band_step(&band); }
OUT(run) void run(void)                 /* 128 frames, left then right */
{
    int i;
    k_band_run(&band, lr, 128);
    for (i = 0; i < 128; i++) { out[i] = lr[2 * i]; out[128 + i] = lr[2 * i + 1]; }
}
/* a cut's picture: w by h, its phrase's cells, the one at `at` as loud as lit */
OUT(draw) void draw(int c, int p, int turn, int loop, float trim, int w, int h, int at, float lit, uint32_t ms)
{
    const k_cut *k = &K_CUT[c];
    k_how how = { turn, loop, trim, 0, 0 };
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
        q.lit = at >= i && at < i + (o.hold > 1 ? o.hold : 1) ? lit : 0.0f;
        q.weight = o.c == 'X' ? 1.0f : o.c == 'o' ? 0.0f : 0.5f;
        q.dim = 1.0f; q.r = k->r; q.g = k->g; q.b = k->b;
        q.seed = (uint32_t)(c * 16 + i); q.ms = ms;
        k_look(k->look, &q);
        any = 1;
    }
    (void)any;
}
#endif
