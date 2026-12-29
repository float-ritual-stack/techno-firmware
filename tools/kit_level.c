/* SPDX-License-Identifier: MPL-2.0 */
/* How loud each cut of the kit is, and what its db in parts/k_cuts.h should be to sit at its lane's level.
 *     cc -O2 -Iparts tools/kit_level.c -lm -o build/kit_level && build/kit_level [write parts/k_cuts.h]
 * Each plays the first phrase of its lane that suits it, eight bars at 122, with the WAREHOUSE kick shaking and drowning what
 * listens to it. Measured: the loudest tenth of its 50 ms windows, with what is under LOW_HZ of its lane counted less (an ear
 * does; for the low lane also with what is under 200 counted less, half and half, or a filter that sings is let off). Wanted: a peak for the floor, the rest so many dB under it. `write` puts the numbers in the file. */
#include "k_cuts.h"
#include "k_phrase.h"
#include "k_room.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SR 44100
#define N (SR * 60 / 122 * 32 / 32 * 32)
static float want[KL_N] = { -6.0f, -20.0f, -33.0f, -30.0f, -31.0f, -33.0f };   /* floor: the peak. Others: loudest tenth, dBFS */
#define AIR_PEAK -13.4f
static float low_hz[KL_N] = { 20, 45, 300, 200, 200, 160 };
static float kick[N], wet[N], l[N], r[N], mem[KR_LOW_FLOATS];
/* a cut that is in no lane's row (KL_N) is measured as what it does: one that speaks as a VOICE, one that hums as AIR */
static int lane_of(const k_cut *k) { return k->lane < KL_N ? k->lane : k->voice == KV_THROAT && k->v[KQ_APART] ? KL_AIR : KL_VOICE; }
static int cmp(const void *a, const void *b) { double d = *(const double *)a - *(const double *)b; return d < 0 ? 1 : d > 0 ? -1 : 0; }

static void play(int cut, float *a, float *b, const float *fl, const float *we)
{
    static k_state s;
    const k_cut *k = &K_CUT[cut];
    const k_voice *v = &K_VOICE[k->voice];
    float p[8], step = SR * 15.0f / 122.0f;
    int i, f = k_phrase_first(lane_of(k)), n = k_phrase_count(lane_of(k)), ph = f, lng = k->voice == KV_RUMBLE || k->voice == KV_HUM || k->voice == KV_STRINGS || (k->voice == KV_THROAT && k->v[KQ_APART]);
    uint32_t pos = 0, st = 0;
    k_env e = { 0, 0, 1.0f, 0.0f };
    memset(&s, 0, sizeof s);
    for (i = f; i < f + n; i++) { int h = strchr(K_PHRASE[i].grid, '-') != 0; if (h == lng) { ph = i; break; } }
    for (i = 0; i < 8; i++) p[i] = k->v[i];
    while (pos < N) {
        uint32_t next = (uint32_t)(st * step), to = pos + K_TICK;
        if (pos >= next) {
            k_how h = { 0, 0, 0, 0, 0 };
            k_read_t o;
            k_read(&K_PHRASE[ph], &h, st, &o);
            if (o.c != '.') {
                k_hit q = { o.c == 'X' ? 1.15f : o.c == 'o' ? 0.5f : 1.0f, 43.6535f * powf(2, o.note / 12.0f), o.hold * step + 300, (uint8_t)(st & 15), o.c == '~', o.c == 'X', st };
                v->strike(&s, p, &e, &q);
            }
            st++;
            next = (uint32_t)(st * step);
        }
        if (to > next) to = next;
        if (to > N) to = N;
        e.floor = fl ? fl + pos : 0;
        e.wet = we ? we + pos : 0;
        v->run(&s, p, &e, a + pos, b + pos, to - pos);
        pos = to;
    }
}

int main(int argc, char **argv)
{
    static float db[256];
    static k_lowroom lr;
    int c, i;
    memset(kick, 0, sizeof kick);
    memset(l, 0, sizeof l);
    play(1, kick, l, 0, 0);
    { float pk = 0; for (i = 0; i < N; i++) pk = fmaxf(pk, fabsf(kick[i])); for (i = 0; i < N; i++) kick[i] *= 0.5f / pk; }
    k_lowroom_init(&lr, mem);
    for (i = 0; i + 32 <= N; i += 32) k_lowroom_run(&lr, kick + i, wet + i);
    printf("%-13s %-10s %8s %8s %8s\n", "cut", "from", "peak dB", "loud dB", "db");
    for (c = 0; c < K_CUTS; c++) {
        const k_cut *k = &K_CUT[c];
        static double w[4000];
        int nw = 0, top;
        float pk = 0, hp1 = 0, hp2 = 0, h1 = 0, h2 = 0, g = 1 - expf(-6.2832f * low_hz[lane_of(k)] / SR), loud;
        double sum = 0, mid = 0, tot = 0;
        memset(l, 0, sizeof l);
        memset(r, 0, sizeof r);
        play(c, l, r, kick, wet);
        for (i = 0; i < N; i++) {
            float a = l[i], b = r[i];
            if (!isfinite(a) || !isfinite(b)) { printf("%s: not finite\n", k->name); return 1; }
            pk = fmaxf(pk, fmaxf(fabsf(a), fabsf(b)));
            hp1 += (a - hp1) * g; hp2 += (b - hp2) * g;
            a -= hp1; b -= hp2;
            sum += 0.5 * (a * a + b * b);
            tot += a * a + b * b;
            h1 += (a - h1) * 0.028f; h2 += (b - h2) * 0.028f;
            mid += (a - h1) * (a - h1) + (b - h2) * (b - h2);
            if (i % 2205 == 2204) { w[nw++] = sum / 2205; sum = 0; }
        }
        qsort(w, nw, sizeof w[0], cmp);
        top = nw / 10;
        for (sum = 0, i = 0; i < top; i++) sum += w[i];
        loud = 10 * log10(sum / top + 1e-12);
        if (lane_of(k) == KL_LOW) loud += 5 * log10(mid / tot + 0.02) + 6.0;
        db[c] = want[lane_of(k)] - (lane_of(k) ? loud : 20 * log10f(pk + 1e-9f));
        if (lane_of(k) == KL_AIR)                   /* what cracks is as loud as its cracks, however few they are */
            db[c] = fminf(db[c], AIR_PEAK - 20 * log10f(pk + 1e-9f));
        if (k->voice == KV_HISS)                 /* set with a room, which there is none of here */
            db[c] = 0.1f * k->db;
        printf("%-13s %-10s %8.1f %8.1f %8.1f  (has %.1f)\n", k->name, k->from, 20 * log10f(pk + 1e-9f), loud, db[c], k->db * 0.1);
    }
    if (argc > 2 && !strcmp(argv[1], "write")) {
        static char buf[1 << 20], out[1 << 20];
        FILE *f = fopen(argv[2], "r");
        size_t n;
        char *s = buf, *o = out, tmp[1024];
        int bad;
        if (!f) { perror(argv[2]); return 1; }
        n = fread(buf, 1, sizeof buf - 1, f);
        fclose(f);
        buf[n] = 0;
        for (c = 0; c < K_CUTS; c++) {           /* { "NAME", "FROM", KV, KL, LK, TOY_, DB, { */
            char key[40], *e;
            snprintf(key, sizeof key, "    { \"%s\", \"%s\"", K_CUT[c].name, K_CUT[c].from);
            e = strstr(s, key);
            e = strstr(e, "_, ") + 3;            /* after the colour */
            while (*e != '-' && (*e < '0' || *e > '9')) e = strstr(e, "_, ") + 3;
            memcpy(o, s, (size_t)(e - s)); o += e - s;
            o += sprintf(o, "%d", (int)lrintf(db[c] * 10));
            s = strchr(e, ',');
        }
        strcpy(o, s);
        snprintf(tmp, sizeof tmp, "%s.new", argv[2]);   /* whole beside it first, then in its place */
        if (!(f = fopen(tmp, "w"))) { perror(tmp); return 1; }
        bad = fputs(out, f) < 0;
        bad |= fclose(f) != 0;
        if (bad || rename(tmp, argv[2])) { perror(argv[2]); remove(tmp); return 1; }
    }
    return 0;
}
