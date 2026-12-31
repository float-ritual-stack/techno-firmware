/* SPDX-License-Identifier: MPL-2.0 */
/* The odd ones out, without ears: every preset against the others of its place, every take against the other 35, LOW under every envelope, and every
 * take left alone in GENERATIVE for eight minutes. What stands far outside the rest is named, and it exits with 1. Odd is not wrong: what is meant
 * to be is in ALLOW, with why. It holds no opinion on what is merely a bit bright, and knows nothing of taste.
 *   cc -O3 -ffast-math -std=gnu99 -DTN_ROOMY -Isketches/common -Iparts -Isketches/tenement sketches/tenement/tests/odd.c -lm -o build/odd-check
 *   build/odd-check            the four parts, under two minutes on four cores
 *   build/odd-check alone -v   one of them (alone, takes, low, left, or dials: every dial at both its ends, a list and no verdict), all its numbers
 * The limits come from the builds before three things that a pair of ears caught: STEAM PIPE (2b03aa5), DEPARTURES (7ddd3eb), LOW going missing
 * (8205c70). It names those. It would not have named AIR's dry room, nor a brightness that takes an hour to come. */
#define _DEFAULT_SOURCE
struct k_band;
static void tap(struct k_band *b, int n);
#define K_TAP(b, n) tap((b), (n))
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#define P_ALL P_ALL_OF_THEM   /* (the system's has the core's name) */
#include <sys/wait.h>
#undef P_ALL
#include "core.c"

/* ---- the limits, in dB, and what is allowed past them ---- */
enum { ALONE, TAKES, LOWS, LEFT, DIALS, PARTS };
static const char *PART[PARTS] = { "alone", "takes", "low", "left", "dials" };
#define LOUD 10.0f       /* alone: over the middle of its place */
#define QUIET -13.0f
#define SHARP 12.0f      /* alone: 1 to 3.5 kHz, and over 4.5, when there is enough of it to hear */
#define GONE -17.5f      /* LOW under an envelope, against itself as written */
#define T_MID 6.0f       /* a take: a band against its own low end, over the middle of the takes */
#define T_GLARE 8.5f
#define T_HISS 13.0f
#define L_GLARE 6.5f     /* left alone: the loudest four seconds, over the middle of the takes */
#define L_LOUD 5.0f
static const struct { int part; const char *who, *what, *why; } ALLOW[] = {
    { ALONE, "LOCKER", 0, "METAL's presets are lf1m's pick" },
    { LEFT, "LAST ONE OUT", 0, "FAR SONG's first word fills an empty room, once, as it opens" },
};
#define ALLOWED (int)(sizeof ALLOW / sizeof *ALLOW)

/* ---- listening ---- */
enum { B_K, B_LOW, B_MID, B_GLARE, B_HISS, B_N };
#define WIN 17664            /* 0.4 s, in whole blocks */
#define WINS 3000
#define OUT KL_N
static sk_core c;
static float mem[SK_MEM_FLOATS], win[KL_N + 1][B_N][WINS];
typedef struct { double b0, b1, b2, a1, a2; } biq;
static biq hp38, shelf, lp250, hp250, lp1k, hp1k, lp35, hp45;
static struct { double z[8][2], e[B_N]; } ear[KL_N + 1];
static int nwin, at_n, on;                  /* on: 1 what comes out, 2 each lane as well */
static uint8_t was[WINS][KL_N];              /* which preset a lane had, in each window */
static double through(const biq *q, double *z, double x) { const double y = q->b0 * x + z[0]; z[0] = q->b1 * x - q->a1 * y + z[1]; z[1] = q->b2 * x - q->a2 * y; return y; }
static biq cut(int high, double hz)
{
    const double w = 2 * M_PI * hz / P_SR, al = sin(w) * 0.7071, cs = cos(w), a0 = 1 + al, b = high ? 0.5 * (1 + cs) : 0.5 * (1 - cs);
    const biq q = { b / a0, (high ? -2 : 2) * b / a0, b / a0, -2 * cs / a0, (1 - al) / a0 };
    return q;
}
static biq tilt(double hz, double db)        /* what a head does to loudness: more of what is over 1.5 kHz */
{
    const double A = pow(10, db / 40), w = 2 * M_PI * hz / P_SR, cs = cos(w), k = sqrt(2 * A) * sin(w), a0 = (A + 1) - (A - 1) * cs + k;
    const biq q = { A * ((A + 1) + (A - 1) * cs + k) / a0, -2 * A * ((A - 1) + (A + 1) * cs) / a0, A * ((A + 1) + (A - 1) * cs - k) / a0, 2 * ((A - 1) - (A + 1) * cs) / a0, ((A + 1) - (A - 1) * cs - k) / a0 };
    return q;
}
static void listen_in(int k, double x)
{
    double (*z)[2] = ear[k].z, *e = ear[k].e, y;
    y = through(&hp1k, z[5], x); y = through(&lp35, z[6], y); e[B_GLARE] += y * y;
    if (k < KL_N) return;
    y = through(&shelf, z[0], through(&hp38, z[1], x)); e[B_K] += y * y;
    y = through(&lp250, z[2], x); e[B_LOW] += y * y;
    y = through(&lp1k, z[4], through(&hp250, z[3], x)); e[B_MID] += y * y;
    y = through(&hp45, z[7], x); e[B_HISS] += y * y;
}
static void tap(struct k_band *b, int n)     /* after each lane: what it has added */
{
    static float had[K_TICK], hats[K_TICK];
    uint32_t i;
    if (on < 2) return;
    if (!n) memset(had, 0, sizeof had);
    for (i = 0; i < K_TICK && n < KL_N; i++) { const float now = 0.5f * (b->ml[i] + b->mr[i]), d = now - had[i]; had[i] = now; if (n == KL_DUST) hats[i] = d; else listen_in(n, d); }
    for (i = 0; i < K_TICK && n == KL_N; i++) listen_in(KL_DUST, hats[i] + (b->tile ? 0.5f * b->space.part * (b->tl[i] + b->tr[i]) : 0.0f));   /* (its walls come last) */
}
static int preset_of(int l) { const tn_sound *s = tn_heard(&c, l); const int q = tn_preset_is(&c, s); return q >= 0 ? q : s->cut; }
static uint8_t keep(int id) { return (uint8_t)(id < 200 ? id : id - 200 + 128); }   /* (in a byte) */
static void go(double s)
{
    float b[128];
    long t, n = (long)(s * P_SR);
    int i, j, k;
    for (t = 0; t < n; t += 64) {
        sk_render(&c, b, 64);
        if (!on) continue;
        for (i = 0; i < 64; i++) listen_in(OUT, 0.5 * (b[2 * i] + b[2 * i + 1]));
        if ((at_n += 64) < WIN) continue;
        for (k = 0; k <= KL_N; k++) for (j = 0; j < B_N; j++) { if (nwin < WINS) win[k][j][nwin] = (float)(ear[k].e[j] / at_n); ear[k].e[j] = 0; }
        for (k = 0; k < KL_N && on > 1 && nwin < WINS; k++) was[nwin][k] = keep(preset_of(k));
        nwin += nwin < WINS; at_n = 0;
    }
}
static void listen(int how) { memset(ear, 0, sizeof ear); nwin = at_n = 0; on = how; }
static float db(double e) { return (float)(10 * log10(e + 1e-10)); }
static int by_size(const void *a, const void *b) { const float x = *(const float *)a, y = *(const float *)b; return (x > y) - (x < y); }
static float nearly_top(int j) { static float v[WINS]; memcpy(v, win[OUT][j], sizeof(float) * (size_t)nwin); qsort(v, (size_t)nwin, 4, by_size); return db(v[(int)(0.95 * (nwin - 1) + 0.5)]); }
static float mean(int j) { double x = 0; int i; for (i = 0; i < nwin; i++) x += win[OUT][j][i]; return db(x / nwin); }

/* ---- what is played ---- */
typedef struct { int done, id, lane, at, who; char what[24]; float v[B_N]; } row;
static const char *LANE[KL_N] = { "KICK", "LOW", "DUST", "VOICE", "METAL", "AIR" };
static const char *name_of(int id) { return id < 200 ? K_CUT[id].name : TN_BEND[id - 200].name; }
static int lane_of(int id)
{
    const int l = K_CUT[id < 200 ? id : TN_BEND[id - 200].o.cut].lane;
    return l < KL_N ? l : (id < 200 ? K_CUT[id].v[KQ_APART] : TN_BEND[id - 200].o.v[KQ_APART]) ? KL_AIR : KL_VOICE;
}
static void fresh(void) { memset(mem, 0, sizeof mem); memset(&c, 0, sizeof c); on = 0; sk_init(&c, 7u, mem); }
static void only(int id)                     /* that preset alone in SIDE B's room, on a plain pattern of its place, at one LEVEL */
{
    static const char *PLAIN[KL_N] = { "FOUR", "BY THE BEAT", "SEVEN OF 16", "SEVEN ROUND", "BACK OF IT", "SLOW TURN" };
    const int l = lane_of(id);
    int p = 0;
    while (p < K_PHRASES && strcmp(K_PHRASE[p].name, PLAIN[l])) p++;
    fresh();
    tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0); tn_do(&c, O_TAKE, 5, 0); go(0.6);
    tn_do(&c, O_ALL, 0, 0); tn_do(&c, O_PICK, l, 0); tn_do(&c, O_CUT, id, 0); tn_do(&c, O_ENV, 0, 0); tn_do(&c, O_LFO, 0, 0);
    tn_do(&c, O_PHRASE, p, 0); tn_do(&c, O_FIELD, F_LEVEL, 70); tn_do(&c, O_ALONE, l, 1);
}
static double minutes = 8;
#define STEPS (1 + 7 + 2 * K_PROPS)          /* as it is, the envelopes, the dials' ends */
static void one(int part, int i, row *r)
{
    double most = 0;
    int j, m, k, lo, hi;
    if (part == ALONE) { only(r->id); go(4); listen(1); go(12); for (j = 0; j < B_N; j++) r->v[j] = nearly_top(j); }
    if (part == TAKES) {
        fresh(); tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0); tn_do(&c, O_TAKE, i, 0); go(0.6); tn_do(&c, O_ALL, 0, 0);
        go(6); listen(1); go(i / TN_TAKES == 1 ? 90 : 30);   /* (the second scene is slow to come round) */
        for (j = 0; j < B_N; j++) r->v[j] = mean(j);
    }
    if (part == LOWS || part == DIALS) {
        const int s = i % STEPS, d = s - 8;
        only(r->id);
        strcpy(r->what, "AS WRITTEN");
        if (s && s < 8) { snprintf(r->what, sizeof r->what, "ENVELOPE %d", s); tn_do(&c, O_ALONE, r->lane, 0); tn_do(&c, O_ENV, s, 0); tn_do(&c, O_ALONE, r->lane, 1); }
        if (d >= 0) {
            const tn_sound *is = tn_heard(&c, r->lane);
            const k_prop *q = tn_prop(is, d / 2);
            if (!q->label) return;
            tn_ends(is, d / 2, &lo, &hi);
            snprintf(r->what, sizeof r->what, "%s %d", q->label, d & 1 ? hi : lo);
            tn_do(&c, O_ALONE, r->lane, 0); tn_do(&c, O_FIELD, d / 2, d & 1 ? hi : lo); tn_do(&c, O_ALONE, r->lane, 1);
        }
        go(2.5); listen(1); go(4.4);
        for (j = 0; j < B_N; j++) r->v[j] = nearly_top(j);
    }
    if (part == LEFT) {
        fresh(); tn_do(&c, O_EVENT, EV_GEN, 0); tn_do(&c, O_TAKE, i, 0); go(0.6); listen(2); go(60 * minutes);
        for (j = 0; j < B_N; j++) {
            double run = 0, best = 0;
            for (m = 0; m < nwin; m++) { run += win[OUT][j][m]; if (m > 9) run -= win[OUT][j][m - 10]; if (m > 8 && run > best) { best = run; if (j == B_GLARE) r->at = m; } }
            r->v[j] = db(best / 10);
        }
        for (k = 0, hi = 0; k < KL_N; k++) {  /* whose it is: the lane with the most of it there */
            double sum = 0;
            for (m = r->at - 9; m <= r->at; m++) sum += win[k][B_GLARE][m];
            if (sum > most) { most = sum; hi = k; }
        }
        r->lane = hi; r->who = was[r->at][hi];
    }
    r->done = 1;
}

/* ---- what is said about it ---- */
static int wrong, talk;
static float middle(const float *v, int n) { float w[256]; memcpy(w, v, sizeof(float) * (size_t)n); qsort(w, (size_t)n, 4, by_size); return n & 1 ? w[n / 2] : 0.5f * (w[n / 2 - 1] + w[n / 2]); }
static void odd(int part, const char *who, const char *where, const char *what, float by)
{
    int i;
    for (i = 0; i < ALLOWED; i++)
        if (ALLOW[i].part == part && !strcmp(ALLOW[i].who, who) && (!ALLOW[i].what || !strcmp(ALLOW[i].what, what))) { printf("   (fine: %s, %s %+.1f dB. %s)\n", who, what, by, ALLOW[i].why); return; }
    wrong++;
    printf("ODD ONE OUT  %s (%s): %s, %+.1f dB\n", who, where, what, by);
}
static const char *kept(int w, char *s) { snprintf(s, 24, "%s", w >= 128 ? TN_BEND[w - 128].name : K_CUT[w].name); return s; }
static void judge(int part, const row *r, int n)
{
    float v[B_N][256], mid[B_N];
    int i, j, l, m, as = 0;
    char s[24], t[64];
    if (part == ALONE) for (l = 0; l < KL_N; l++) {
        for (i = m = 0; i < n; i++) if (r[i].lane == l) { for (j = 0; j < B_N; j++) v[j][m] = r[i].v[j]; m++; }
        for (j = 0; j < B_N; j++) mid[j] = middle(v[j], m);
        if (talk) printf("\n%-16s  loud   low   mid glare  hiss   (their middle: %.1f %.1f %.1f %.1f %.1f)\n", LANE[l], mid[0], mid[1], mid[2], mid[3], mid[4]);
        for (i = 0; i < n; i++) if (r[i].lane == l) {
            const float *x = r[i].v;
            if (talk) printf("%-16s %5.1f %5.1f %5.1f %5.1f %5.1f   %+5.1f loud %+5.1f glare %+5.1f hiss\n", name_of(r[i].id), x[0], x[1], x[2], x[3], x[4], x[0] - mid[0], x[3] - mid[3], x[4] - mid[4]);
            if (x[B_K] - mid[B_K] > LOUD) odd(part, name_of(r[i].id), LANE[l], "loud", x[B_K] - mid[B_K]);
            if (x[B_K] - mid[B_K] < QUIET) odd(part, name_of(r[i].id), LANE[l], "quiet", x[B_K] - mid[B_K]);
            if (x[B_GLARE] - mid[B_GLARE] > SHARP && x[B_GLARE] > -26.0f) odd(part, name_of(r[i].id), LANE[l], "glare", x[B_GLARE] - mid[B_GLARE]);
            if (x[B_HISS] - mid[B_HISS] > SHARP && x[B_HISS] > -30.0f) odd(part, name_of(r[i].id), LANE[l], "hiss", x[B_HISS] - mid[B_HISS]);
        }
    }
    if (part == TAKES) {
        static const float MOST[B_N] = { 0, 0, T_MID, T_GLARE, T_HISS };
        static const char *BAND[B_N] = { 0, 0, "honk", "glare", "hiss" };
        for (j = B_MID; j < B_N; j++) { for (i = 0; i < n; i++) v[j][i] = r[i].v[j] - r[i].v[B_LOW]; mid[j] = middle(v[j], n); }
        if (talk) printf("\n%-16s  loud  honk glare  hiss   (over the middle take, against its own low end)\n", "TAKES");
        for (i = 0; i < n; i++) {
            if (talk) printf("%-16s %5.1f %+5.1f %+5.1f %+5.1f\n", tn_take_name(i), r[i].v[0], v[B_MID][i] - mid[B_MID], v[B_GLARE][i] - mid[B_GLARE], v[B_HISS][i] - mid[B_HISS]);
            for (j = B_MID; j < B_N; j++) if (v[j][i] - mid[j] > MOST[j]) odd(part, tn_take_name(i), "with everything on", BAND[j], v[j][i] - mid[j]);
        }
    }
    if (part == LOWS || part == DIALS) for (i = 0; i < n; i++) {
        if (i % STEPS == 0) { as = i; if (talk || part == DIALS) printf("\n%s, %s: loud %.1f glare %.1f hiss %.1f\n", LANE[r[i].lane], name_of(r[i].id), r[i].v[0], r[i].v[3], r[i].v[4]); }
        else if (r[i].what[0] && r[i].done) {
            if (talk || part == DIALS) printf("  %-22s %+6.1f loud  glare %.1f  hiss %.1f\n", r[i].what, r[i].v[0] - r[as].v[0], r[i].v[3], r[i].v[4]);
            if (part == LOWS && r[i].v[0] - r[as].v[0] < GONE) { snprintf(t, sizeof t, "LOW, %s", r[i].what); odd(part, name_of(r[i].id), t, "gone", r[i].v[0] - r[as].v[0]); }
        }
    }
    if (part == LEFT) {
        for (j = 0; j < B_N; j++) { for (i = 0; i < n; i++) v[j][i] = r[i].v[j]; mid[j] = middle(v[j], n); }
        if (talk) printf("\n%-16s  loud glare  hiss   at  (its loudest four seconds. The middle take: %.1f %.1f %.1f)\n", "LEFT ALONE", mid[0], mid[3], mid[4]);
        for (i = 0; i < n; i++) {
            snprintf(t, sizeof t, "left alone, at %d:%02d, %s", (int)(r[i].at * 0.4) / 60, (int)(r[i].at * 0.4) % 60, kept(r[i].who, s));
            if (talk) printf("%-16s %5.1f %5.1f %5.1f  %4d  %s, %s\n", tn_take_name(i), r[i].v[0], r[i].v[3], r[i].v[4], (int)(r[i].at * 0.4), LANE[r[i].lane], s);
            if (r[i].v[B_GLARE] - mid[B_GLARE] > L_GLARE) odd(part, tn_take_name(i), t, "glare", r[i].v[B_GLARE] - mid[B_GLARE]);
            if (r[i].v[B_K] - mid[B_K] > L_LOUD) odd(part, tn_take_name(i), "left alone", "loud", r[i].v[B_K] - mid[B_K]);
        }
    }
}
static void part_of(int part, int cores)
{
    const int all = K_CUTS + TN_BENDS;
    int *next, i, n = 0, id;
    row *r = mmap(0, sizeof(row) * (size_t)(all * STEPS), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    next = mmap(0, 64, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (part == TAKES || part == LEFT) n = TN_SCENES * TN_TAKES;
    else for (i = 0; i < all; i++) {
        int s;
        id = i < K_CUTS ? i : 200 + i - K_CUTS;
        if (part == LOWS && lane_of(id) != KL_LOW) continue;
        for (s = 0; s < (part == ALONE ? 1 : STEPS); s++) { r[n].id = id; r[n].lane = lane_of(id); n++; }
    }
    fflush(stdout);
    for (i = 0; i < cores; i++) if (!fork()) {
        int k;
        while ((k = __sync_fetch_and_add(next, 1)) < n) { if (part == LOWS && k % STEPS > 7) r[k].done = 1; else { one(part, k, &r[k]); r[k].done = 1; } }
        _exit(0);
    }
    while (wait(0) > 0) { }
    for (i = 0; i < n; i++) if (!r[i].done) { wrong++; printf("NOT HEARD  %s: it stopped the program that played it\n", part == TAKES || part == LEFT ? tn_take_name(i) : name_of(r[i].id)); }
    judge(part, r, n);
    printf("%s: %d heard\n", PART[part], part == LOWS ? n / STEPS * 8 : n);
}
int main(int argc, char **argv)
{
    int i, j, some = 0, pick[PARTS] = { 0 };
    const long cores = sysconf(_SC_NPROCESSORS_ONLN);
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v")) { talk = 1; continue; }
        for (j = 0; j < PARTS && strcmp(argv[i], PART[j]); j++) { }
        if (j < PARTS) pick[j] = some = 1;
        else if (atof(argv[i]) > 0) minutes = atof(argv[i]) < 19 ? atof(argv[i]) : 19;   /* (how long they are left alone) */
        else { printf("alone, takes, low, left, dials, -v, or a number of minutes\n"); return 2; }
    }
    hp38 = cut(1, 38); shelf = tilt(1500, 4); lp250 = cut(0, 250); hp250 = cut(1, 250); lp1k = cut(0, 1000); hp1k = cut(1, 1000); lp35 = cut(0, 3500); hp45 = cut(1, 4500);
    for (j = 0; j < PARTS; j++) if (some ? pick[j] : j != DIALS) part_of(j, cores < 1 ? 1 : cores > 8 ? 8 : (int)cores);
    if (wrong) printf("%d to look at\n", wrong); else printf("nothing stands out\n");
    return wrong != 0;
}
