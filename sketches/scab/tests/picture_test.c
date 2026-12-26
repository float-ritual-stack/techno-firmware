/* SPDX-License-Identifier: MPL-2.0 */
/* SCAB's memory, tested (make sketch S=scab builds and runs a file of this name): however it is knocked, it heals into a bar it remembers,
 * the kick's first beat is always there, a taught bar comes back as it was taught; and left alone it moves on, and is never silent. */
#include <stdio.h>
#include "core.h"

static sk_core c;
static float mem[SK_MEM_FLOATS], out[1024];
static uint32_t rz = 99u;
static int bad;

static int any(int n) { rz = rz * 1664525u + 1013904223u; return (int)((rz >> 12) % (uint32_t)n); }
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static float play(int steps)                 /* so many 16ths; how loud, summed */
{
    uint32_t to = c.step + (uint32_t)steps, i;
    float e = 0.0f;
    while (c.step < to) {
        sk_render(&c, out, 512);
        for (i = 0; i < 1024; i += 16)
            e += out[i] * out[i];
    }
    return e;
}
static int wrong(void) { sc_op op[80]; return c.at < 0 ? 99 : sc_plan(&c, c.at, op, 80); }

int main(void)
{
    int i, k, home = 0, same = 0, one = 1, silent = 0, moves = 0, was = 0, late = 0;
    sc_bar b;
    sc_op op[80];
    sk_init(&c, 1u, mem);
    sc_do(&c, SC_SET, T_ITCH, 0); sc_do(&c, SC_SET, T_STAYS, 0); sc_do(&c, SC_SET, T_FORGETS, 0);
    sc_do(&c, SC_SET, T_HEALS, 7); sc_do(&c, SC_SET, T_SLIPS, 1);
    for (i = 0; i < 80; i++) {
        int from = c.at, t;
        if (i % 5 == 4)
            for (k = 0; k < 30; k++)
                sc_do(&c, SC_POKE, any(16), any(6) - 1);
        else
            sc_do(&c, SC_KNOCK, 1 + any(24), 0);
        one &= c.now.v[L_KICK][0] > 0;
        for (t = 0; wrong() && t < 200; t++)
            play(1);
        home += !wrong();
        same += c.at == from;
        late = t > late ? t : late;
    }
    printf("  80 knocks: %d healed, %d of them into the bar they came from, the slowest in %d 16ths\n", home, same, late);
    check(home == 80, "every knock heals into a bar it remembers");
    check(same > 20 && same < 80, "sometimes into another one");
    check(one, "the kick never leaves the first beat");
    sc_do(&c, SC_SET, T_SCARS, 0);
    sc_do(&c, SC_KNOCK, 12, 0);
    b = c.now;
    sc_do(&c, SC_TEACH, 2, 0);
    sc_do(&c, SC_PULL, 0, 0);
    play(120);
    check(c.at == 0, "it goes to the bar it is sent to");
    sc_do(&c, SC_PULL, 2, 0);
    play(120);
    for (i = k = 0; i < 80; i++)
        k += c.now.v[i / 16][i % 16] != b.v[i / 16][i % 16];
    check(c.at == 2 && !k, "a taught bar comes back as it was taught");
    sc_do(&c, SC_WAIT, 1, 0);
    sc_do(&c, SC_KNOCK, 9, 0);
    k = sc_plan(&c, c.to, op, 80);
    play(64);
    check(k && sc_plan(&c, c.to, op, 80) == k, "nothing heals while a hand holds it open");
    sk_init(&c, 3u, mem);
    for (i = 0; i < 160; i++) {
        silent += play(16) < 1.0f;
        if (c.at >= 0 && c.at != was)
            moves++, was = c.at;
    }
    printf("  left alone for 160 bars: it moved on %d times\n", moves);
    check(moves >= 3 && moves <= 10, "it moves on, and not all the time");
    check(!silent, "no bar is silent");
    return bad > 0;
}
