/* SPDX-License-Identifier: MPL-2.0 */
/* Coffee table mode: a toy played with one dial and four buttons (coffee/README.md). It is compiled into the toy's browser build only
 * (fm1-base's APP_WEB: this file sees all of the app's app.c), so neither the toy's sources nor its firmware change.
 * A toy's web.c says, before including this:
 *   CF_SOUND(k, p)      value p of the toy's own sound k
 *   MOOD[4]             which of its sounds each button is
 *   MOVES[]             what the dial moves: a value at the far end and at the near end. In the middle it is the toy's own
 *   KEEP[]              values that are the same whatever the mood
 *   FLIP[]              values that are choices, or would shift a pattern in time: they change on the one, never on the way
 *   cf_open(seed)       where it begins;  cf_lean(on)  a button held;  cf_again()  the button of the mood that is on, tapped again
 * A toy that has moods of its own also says CF_OWN_MOODS, and: cf_go(b)  to button b's mood;  cf_now()  the button of the mood it is in,
 * -1 when it has gone on to one without a button;  cf_ran()  after each run. The dial then works over MOOD[]'s sound as the mood bends it.
 * The dial goes 0..1. Left alone for a while it wanders a little round where the hand left it, and a hand takes it from where it is. */
#include <math.h>

#define CF_EXPORT __attribute__((used, visibility("default")))
#define CF_ALONE 45.0f                   /* seconds without a hand before it wanders */
#define CF_FAR 0.16f                     /* and how far, to each side */

static struct {
    float cur[NP], home, pos, alone, slow, t;
    int mood, was, open;
} cf;

static int cf_flips(int p)
{
    uint32_t i;
    for (i = 0; i < sizeof FLIP; i++)
        if (FLIP[i] == p)
            return 1;
    return 0;
}

static float cf_mix(int p, float a, float b, float x)   /* Hz go by their ratio */
{
    return SK_PAR[p].unit[0] == 'H' && a > 0.0f && b > 0.0f ? a * powf(b / a, x) : a + (b - a) * x;
}

/* where value p belongs with this mood and the dial at d */
static float cf_at(int p, float d)
{
    float v = (float)CF_SOUND(MOOD[cf.mood], p);
    uint32_t i;
    for (i = 0; i < sizeof KEEP / sizeof KEEP[0]; i++)
        if (KEEP[i].p == p)
            v = KEEP[i].v;
    for (i = 0; i < sizeof MOVES / sizeof MOVES[0]; i++)
        if (MOVES[i].p == p) {
            float e = d < 0.5f ? MOVES[i].far : MOVES[i].near;
            e = MOVES[i].abs ? e : 0.01f * e * v;
            e = fminf(e, (float)SK_PAR[p].hi);   /* so that it goes on changing to the end */
            v = cf_mix(p, v, e, d < 0.5f ? 1.0f - 2.0f * d : 2.0f * d - 1.0f);
        }
    return v < SK_PAR[p].lo ? SK_PAR[p].lo : v > SK_PAR[p].hi ? SK_PAR[p].hi : v;
}

static float cf_ease(float s, uint32_t n) { return 1.0f - expf(-(float)n / (s * 44100.0f)); }

/* n samples are about to be made: the worklet calls it before each quantum */
CF_EXPORT void coffee_run(uint32_t n)
{
    int p, s = sk_step(&core), one = s == 0 && cf.was != 0;
    float k, to, w;
    if (!cf.open)
        return;
    cf.was = s;
    cf.alone += (float)n / 44100.0f;
    w = (cf.alone - CF_ALONE) / 40.0f;
    w = w < 0.0f ? 0.0f : w > 1.0f ? 1.0f : w;
    to = cf.home;
    if (w > 0.0f) {                      /* two slow waves that never meet the same way; turned right down it stays down */
        cf.t += (float)n / 44100.0f;
        to += w * CF_FAR * fminf(1.0f, 5.0f * cf.home) * (0.6f * sinf(6.2831853f * cf.t / 97.0f) + 0.4f * sinf(6.2831853f * cf.t / 233.0f));
    }
    to = to < 0.0f ? 0.0f : to > 1.0f ? 1.0f : to;
    cf.pos += (to - cf.pos) * cf_ease(0.08f, n);
    cf.slow = cf.slow > 0.0f ? cf.slow - (float)n / 44100.0f : 0.0f;
    k = cf_ease(cf.slow > 0.0f ? 1.6f : 0.12f, n);
    for (p = 0; p < NP; p++) {
        to = cf_at(p, cf.pos);
        if (!cf_flips(p))
            cf.cur[p] = cf_mix(p, cf.cur[p], to, k);
        else if (one)
            cf.cur[p] = to;
        want[p] = (int16_t)lrintf(cf.cur[p]);
    }
#ifdef CF_OWN_MOODS
    cf_ran();
#endif
}

CF_EXPORT void coffee_turn(float by)
{
    if (cf.alone > 0.6f)
        cf.home = cf.pos;                /* a new hand takes it from where it is now, wandered or not */
    cf.home += by;
    cf.home = cf.home < 0.0f ? 0.0f : cf.home > 1.0f ? 1.0f : cf.home;
    cf.alone = cf.t = 0.0f;
}

CF_EXPORT int coffee_button(void)        /* the button of the mood that is on; -1: none has it */
{
#ifdef CF_OWN_MOODS
    return cf_now();
#else
    return cf.mood;
#endif
}

CF_EXPORT void coffee_mood(int m)
{
    if (m < 0 || m > 3)
        return;
    if (m == coffee_button()) {
        cf_again();
        return;
    }
    cf.mood = m;
#ifdef CF_OWN_MOODS
    cf_go(m);
#endif
    cf.slow = 9.0f;                      /* it slides over, and what is a choice waits for the one */
}

CF_EXPORT void coffee_lean(int on) { cf_lean(on); }

CF_EXPORT void coffee_open(uint32_t seed, int mood, float dial)
{
    int p;
    cf.mood = mood & 3;
    cf.home = cf.pos = dial;
    for (p = 0; p < NP; p++) {
        cf.cur[p] = cf_at(p, dial);
        want[p] = (int16_t)lrintf(cf.cur[p]);
    }
    cf.open = 1;
    cf_open(seed);
#ifdef CF_OWN_MOODS
    cf_go(cf.mood);
#endif
}

CF_EXPORT float coffee_pos(void) { return cf.pos; }
CF_EXPORT int coffee_step(void) { return sk_step(&core); }
CF_EXPORT int coffee_value(int p) { return p >= 0 && p < NP ? want[p] : -99999; }   /* for the test */
CF_EXPORT int coffee_own(int p) { return CF_SOUND(MOOD[cf.mood], p); }
CF_EXPORT int coffee_values(void) { return NP; }
#ifdef CF_OWN_MOODS
CF_EXPORT int coffee_moods(void) { return 1; }
#endif
