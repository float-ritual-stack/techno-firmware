/* Every knob of a scene, with everything in it playing: does each stretch of it change what is heard, and does the change stay when the hand has gone?
 *
 *     gcc -O2 -std=c99 -D_GNU_SOURCE -Iparts -Isketches/common -Isketches/tenement sketches/tenement/core.c sketches/tenement/tests/knobs.c -lm -o build/knobs
 *     build/knobs TAKE [PART PARTS [NAMES [all]]]
 *
 * TAKE: scene * 4 + take. Parts: to run several side by side, "0 4" .. "3 4". Names: only these knobs, "ECHO,LOW TONE" ("-": every one).
 * all: also, for every one of them, how far it moves things in the hand and twelve bars after
 *
 * Every knob is set to eleven places (five clicks apart; one with few places: to each), from the same moment of the same take, and the places are compared:
 * loudness in eighths of a second and nine octaves, left and right (A weighted; only what is within 35 dB of the loudest). Something is heard if
 * three of those move by 1 dB or more, or a sound's hits move by 3 ms. A fifth of a knob's way or more with nothing to hear fails: it is tried again with its
 * sound alone. Heard there, it is BURIED; if not, DEAD.
 * FADES: from one end to the other, less than half of the change is left twelve bars after the hand let go. What it prints is only what fails */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BANDS 9
#define SIDE (2 * BANDS)
#define FRAMES 420
#define HITS 64
typedef struct { float db[FRAMES][SIDE]; int n; uint32_t at[KL_N][HITS]; int hits[KL_N]; } heard;

static float mem[SK_MEM_FLOATS], mem0[SK_MEM_FLOATS];
static sk_core c, c0;
static const float A_DB[BANDS] = { -39.4f, -26.2f, -16.1f, -8.6f, -3.2f, 0.0f, 1.2f, 1.0f, -1.1f };   /* 31 Hz .. 8 kHz */

static void listen(heard *h, int from, int bars)   /* from the snapshot's moment, with what was done to it since */
{
    static float co[BANDS][3];
    float z[SIDE][2], e[SIDE], b[2 * 64];
    const float bar = 4.0f * 60.0f / tn_scene_bpm(c.hand.name / TN_TAKES) * P_SR;
    const long start = (long)(bar * (float)from), end = start + (long)(bar * (float)bars), len = (long)(P_SR / 8);
    uint32_t was[KL_N];
    float wait[KL_N] = { 0 };
    long t = 0, in = 0;
    memset(z, 0, sizeof z);
    memset(e, 0, sizeof e);
    memset(h->hits, 0, sizeof h->hits);
    h->n = 0;
    for (int k = 0; k < BANDS; k++) {
        double w = 2 * M_PI * 31.25 * (1 << k) / P_SR, al = sin(w) * 0.7071 / 2 * 1.414, a0 = 1 + al;
        co[k][0] = (float)(al / a0); co[k][1] = (float)(-2 * cos(w) / a0); co[k][2] = (float)((1 - al) / a0);
    }
    for (int l = 0; l < KL_N; l++)
        was[l] = c.b.lane[l].hits;
    for (; t < end; t += 64) {
        sk_render(&c, b, 64);
        for (int l = 0; l < KL_N; l++) {
            const int struck = c.b.lane[l].late > 0 ? wait[l] > 0 && c.b.lane[l].togo[0] <= 0 : c.b.lane[l].hits != was[l];   /* when it sounds, not when it was due */
            wait[l] = c.b.lane[l].togo[0];
            if (struck && t >= start && h->hits[l] < HITS)
                h->at[l][h->hits[l]++] = (uint32_t)(t - start);
            was[l] = c.b.lane[l].hits;
        }
        if (t < start - len)
            continue;
        for (int i = 0; i < 64; i++)
            for (int s = 0; s < 2; s++)
                for (int k = 0; k < BANDS; k++) {
                    float *q = z[s * BANDS + k], x = b[2 * i + s], y = co[k][0] * x + q[0];
                    q[0] = q[1] - co[k][1] * y;
                    q[1] = -co[k][0] * x - co[k][2] * y;
                    e[s * BANDS + k] += y * y;
                }
        if (t < start) {
            memset(e, 0, sizeof e);
            continue;
        }
        if ((in += 64) >= len && h->n < FRAMES) {
            for (int k = 0; k < SIDE; k++) {
                h->db[h->n][k] = 10.0f * log10f(e[k] / (float)in + 1e-12f) + A_DB[k % BANDS];
                e[k] = 0;
            }
            h->n++;
            in = 0;
        }
    }
}

static int differ(const heard *a, const heard *b, float *much)   /* how many places move by a dB; and the mean of how far they move */
{
    int n = 0, all = 0;
    float sum = 0;
    for (int f = 0; f < a->n && f < b->n; f++) {
        float top = -200;
        for (int k = 0; k < SIDE; k++)
            top = fmaxf(top, fmaxf(a->db[f][k], b->db[f][k]));
        if (top < -75)
            continue;
        for (int k = 0; k < SIDE; k++)
            if (fmaxf(a->db[f][k], b->db[f][k]) > top - 35) {
                float d = fminf(fabsf(a->db[f][k] - b->db[f][k]), 24);
                n += d >= 1;
                sum += d;
                all++;
            }
    }
    if (much)
        *much = all ? sum / (float)all : 0;
    return n;
}

static int moved(const heard *a, const heard *b)
{
    for (int l = 0; l < KL_N; l++) {
        if (a->hits[l] != b->hits[l])
            return 1;
        for (int i = 0; i < a->hits[l]; i++)
            if (labs((long)a->at[l][i] - (long)b->at[l][i]) >= (long)(0.003 * P_SR) - 4)
                return 1;
    }
    return 0;
}

static void back(void) { memcpy(&c, &c0, sizeof c); memcpy(mem, mem0, sizeof mem); }

static void to(int lane, int f, int v, int solo)
{
    back();
    if (lane >= 0) {
        tn_do(&c, O_PICK, lane, 0);
        if (solo)
            tn_do(&c, O_ALONE, lane, 1);
        tn_do(&c, O_FIELD, f, v);
    } else
        tn_do(&c, O_DIAL, f, v);
}

static const char *const P_NAME[P_LEVEL] = { 0, 0, 0, 0, 0, 0, 0, 0, "SPACE", "WEIGHT", "DEPTH", "TEMPO", "KEY", "SWING", "ROOM", "ECHO", "LID", "RING" };
static const char *const F_NAMES[F_N - K_PROPS] = { "ATTACK", "HOLD", "DECAY", "SUSTAIN", "RATE", "AMOUNT", "SHAPE", "TO", "LEVEL", "TURN", "LOOP", "TRIM", "NEAR", "LATE", "NAME", "STUCK", "HABIT", "ECHO", "ROOM" };
static const char *const L_NAME[KL_N] = { "KICK", "LOW", "HATS", "VOICE", "METAL", "AIR" };

int main(int argc, char **argv)
{
    static heard h[24], far[2], solo[2];
    const int take = atoi(argv[1]), part = argc > 3 ? atoi(argv[2]) : 0, parts = argc > 3 ? atoi(argv[3]) : 1;
    int knobs = 0, pairs = 0, dead = 0, buried = 0, fades = 0, at = 0;
    memset(mem, 0, sizeof mem);
    memset(&c, 0, sizeof c);
    sk_init(&c, 7, mem);
    tn_do(&c, O_EVENT, EV_GEN + M_NOO, 0);
    tn_do(&c, O_TAKE, take, 0);
    tn_do(&c, O_ALL, 0, 0);
    { heard *w = &h[0]; listen(w, 0, 8); }
    memcpy(&c0, &c, sizeof c);
    memcpy(mem0, mem, sizeof mem);
    for (int lane = -1; lane < KL_N; lane++)
        for (int f = 0; f < (lane < 0 ? P_LEVEL : F_N); f++) {
            int lo = 0, hi = 100, n = 11, v[24], is;
            char name[40];
            if (lane < 0 && f >= P_LEAN && f <= P_ROAM)
                continue;                /* (what GENERATIVE does over minutes) */
            if (lane == 0 && f >= F_NEAR)
                continue;                /* the kick is no train */
            if (lane >= 0 && f >= F_NEAR && take / TN_TAKES != TN_STATION)
                continue;
            back();
            if (lane >= 0) {
                const tn_sound *s = tn_heard(&c, lane);
                tn_ends(s, f, &lo, &hi);
                is = tn_field(s, f);
                snprintf(name, sizeof name, "%s %s", L_NAME[lane], f < K_PROPS ? tn_prop(s, f)->label : F_NAMES[f - K_PROPS]);
                if (f < K_PROPS && (!tn_prop(s, f)->label || hi <= lo))
                    continue;
            } else {
                is = tn_dial(&c, f);
                lo = SK_PAR[f].lo;
                hi = SK_PAR[f].hi;
                snprintf(name, sizeof name, "%s", f <= P_BIG4 ? TN_BIG[take / TN_TAKES][f].name : P_NAME[f]);
            }
            if ((argc > 4 && argv[4][0] != '-' && !strstr(argv[4], name)) || at++ % parts != part)
                continue;                /* argv[4]: only these, "ECHO,LOW NEAR" */
            if (hi - lo + 1 <= 18)
                n = hi - lo + 1;
            for (int i = 0; i < n; i++) {
                float x = n > 1 ? (float)i / (float)(n - 1) : 0;
                v[i] = lo + (int)(0.5f + (float)(hi - lo) * (hi - lo > 700 ? powf(x, 2.2f) : x));
                to(lane, f, v[i], 0);
                listen(&h[i], 1, 4);
            }
            knobs++;
            pairs += n - 1;
            for (int i = 0; i + 1 < n;) {   /* how far can it go from here with nothing to hear? */
                int j = i, k, heard_alone = 0;
                while (j + 1 < n && differ(&h[i], &h[j + 1], 0) < 3 && !moved(&h[i], &h[j + 1]))
                    j++;
                k = j - i;
                if (k && k * 5 >= n - 1) {
                    if (lane >= 0) {
                        to(lane, f, v[i], 1), listen(&solo[0], 1, 4);
                        to(lane, f, v[j], 1), listen(&solo[1], 1, 4);
                        heard_alone = differ(&solo[0], &solo[1], 0) >= 3;
                    }
                    printf("%-18s %s from %d to %d (%d..%d, stands at %d)\n", name, heard_alone ? "BURIED" : "DEAD", v[i], v[j], lo, hi, is);
                    *(heard_alone ? &buried : &dead) += k;
                }
                i = j > i ? j : i + 1;
            }
            {   /* a hand goes from where it is to the end that is further, and lets go */
                float soon, late;
                back();
                is = lane >= 0 ? tn_field(tn_heard(&c, lane), f) : tn_dial(&c, f);
                to(lane, f, is, 0), listen(&far[0], 1, 4);
                to(lane, f, is - lo > hi - is ? lo : hi, 0), listen(&far[1], 1, 4);
                differ(&far[0], &far[1], &soon);
                to(lane, f, is, 0), listen(&far[0], 13, 4);
                to(lane, f, is - lo > hi - is ? lo : hi, 0), listen(&far[1], 13, 4);
                differ(&far[0], &far[1], &late);
                if (argc > 5)
                    printf("%-18s . %.2f dB in the hand, %.2f dB twelve bars after\n", name, soon, late);
                if (soon > 0.05f && late < 0.5f * soon) {
                    fades++;
                    printf("%-18s fades: %.2f dB at first, %.2f dB twelve bars later\n", name, soon, late);
                }
            }
            fflush(stdout);
        }
    printf("= %d knobs, %d stretches: %d dead, %d buried; %d fade\n", knobs, pairs, dead, buried, fades);
    return 0;
}
