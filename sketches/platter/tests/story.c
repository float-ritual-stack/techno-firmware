/* SPDX-License-Identifier: MPL-2.0 */
/* PLATTER's hands, without the app: a wav of a drag, a spin-up, a backspin, a ring held and cut again; and what must be so.
 *   cc -O2 -Isketches/common -Iparts -Isketches/platter sketches/platter/core.c sketches/platter/tests/story.c -lm && ./a.out OUT.wav */
#include "core.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sk_core c;
static float mem[SK_MEM_FLOATS];
static FILE *f;
static uint32_t frames;
static int bad;

static float go(float s)                 /* s seconds; the loudest it got, over 25 Hz or so as it comes out */
{
    uint32_t n = (uint32_t)(s * 44100.0f), i;
    float top = 0.0f, b[512];
    while (n) {
        uint32_t m = n > 256 ? 256 : n;
        sk_render(&c, b, m);
        for (i = 0; i < 2 * m; i++) {
            int16_t v = (int16_t)(32767.0f * b[i]);
            if (!isfinite(b[i]) || fabsf(b[i]) >= 1.0f)
                bad++, printf("FAILED: a sample of %g\n", (double)b[i]);
            top = fabsf(b[i]) > top ? fabsf(b[i]) : top;
            if (f)
                fwrite(&v, 2, 1, f);
        }
        frames += m;
        n -= m;
    }
    return top;
}
static void say(const char *s) { printf("%7.2f s  bar %3d.%02d  %s\n", (double)frames / 44100.0, (int)((c.at - PL_ZERO) >> PL_BITS) + 1, sk_step(&c) + 1, s); }
static void must(int ok, const char *s) { printf("%s: %s\n", ok ? "  ok" : "  FAILED", s); bad += !ok; }
static int together(void) { return (c.at & PL_MASK) == (c.clock & PL_MASK) && c.at_f == c.clock_f; }
static float back(void)                  /* wait for it to have come back: how long it took, in bars */
{
    uint32_t was = c.landed;
    int32_t from = c.clock;
    int k;
    for (k = 0; k < 4000 && c.landed == was; k++)
        go(0.004f);
    say("back");
    must(c.landed == was + 1 && together(), "the record's one is the clock's one, to the sample");
    return (float)(c.clock - from) / PL_RING;
}

int main(int argc, char **argv)
{
    uint8_t h[44] = "RIFF\0\0\0\0WAVEfmt \20\0\0\0\1\0\2\0\x44\xac\0\0\x10\xb1\2\0\4\0\20\0data";
    int i, r, cuts;
    float t, worst = 0.0f;
    f = argc > 1 ? fopen(argv[1], "wb") : 0;
    if (f)
        fwrite(h, 1, 44, f);
    sk_init(&c, 1, mem);
    go(10.8f);
    say("the red line: dragged to a sixteenth");
    pl_drag(&c, DRAG_LINE);
    go(4.0f);
    must(fabsf(c.drag - 0.0625f) < 0.002f, "at a sixteenth of its speed");
    pl_drag(&c, 0);
    say("let go");
    printf("        %.2f bars to come back\n", (double)back());
    go(3.6f);
    say("half speed for two bars");
    pl_drag(&c, DRAG_HALF);
    go(3.6f);
    pl_drag(&c, 0);
    back();
    go(3.6f);
    say("spun back");
    pl_drag(&c, DRAG_BACK);
    go(1.6f);
    pl_drag(&c, 0);
    back();
    go(3.6f);
    say("two rings back, and round and round");
    r = c.ring;
    pl_ring(&c, -2);
    must(c.ring == ((r - 2) & 7) && !c.cutting, "the needle is two rings back and the lathe is up");
    go(3.6f);
    must(c.ring == ((r - 2) & 7), "and it stays there");
    say("cut again: the first slices, held");
    go(0.6f);
    pl_key(&c, 0, 1);
    go(0.9f);
    pl_key(&c, 0, 0);
    go(1.8f);
    for (cuts = i = 0; i < 16; i++)
        cuts += c.cut[c.ring][i] != 0;
    printf("        %d slices of 16 are others\n", cuts);
    must(cuts >= 5 && cuts <= 10, "a held key for half a turn leaves about eight");
    go(3.6f);
    say("healed, and the lathe down again");
    pl_heal(&c);
    pl_lathe(&c, 1);
    go(5.4f);
    must(c.cutting && c.l_ring == c.head && c.ring == c.head, "new bars again");
    say("the motor off");
    pl_motor(&c, 0);
    go(5.0f);
    must(c.drag == 0.0f, "it stands");
    t = go(1.0f);
    printf("        what is left in the room after five seconds: %.1f dBFS\n", 20.0 * log10((double)t + 1e-9));
    pl_motor(&c, 1);
    back();
    go(3.6f);
    if (f) {
        uint32_t d = frames * 4, k = d + 36;
        fseek(f, 4, SEEK_SET); fwrite(&k, 4, 1, f);
        fseek(f, 40, SEEK_SET); fwrite(&d, 4, 1, f);
        fclose(f);
        f = 0;
    }
    /* from anywhere, after any drag, at every speed */
    srand(3);
    for (i = 0; i < 400; i++) {
        uint32_t was = c.landed;
        int k = 1 + rand() % (DRAGS - 1);
        int32_t from;
        sk_deep(&c, S_RPM, rand() % 3);
        sk_deep(&c, S_PITCH, rand() % 500 - 300);
        pl_drag(&c, k);
        go(0.02f + 0.002f * (float)(rand() % 1500));
        pl_drag(&c, 0);
        from = c.clock;
        if (!c.landing) {
            must(0, "a way back was found");
            break;
        }
        while (c.landed == was)
            go(0.01f);
        t = (float)(c.clock - from) / PL_RING;
        worst = t > worst ? t : worst;
        if (!together()) {
            must(0, "together again");
            break;
        }
    }
    printf("  400 drags of every kind: all back on the one, the longest took %.2f bars\n", (double)worst);
    printf(bad ? "%d FAILED\n" : "story: ok\n", bad);
    return bad != 0;
}
