/* SPDX-License-Identifier: MPL-2.0 */
/* QUARTERS' tape, tested (make sketch S=quarters builds and runs a file of this name): what a hand did comes back at a quarter of the speed,
 * only where the hand was; the other speeds and ways; undo; twenty minutes alone. */
#include <stdio.h>
#include "core.h"

static sk_core c;
static float mem[SK_MEM_FLOATS], out[2 * QT_CTL];
static int bad;
static void check(int ok, const char *what) { printf("  %s %s\n", ok ? "ok" : "FAIL", what); bad += !ok; }
static void go(int looks) { while (looks-- > 0) sk_render(&c, out, QT_CTL); }
static float off(float a, float b) { return a > b ? a - b : b - a; }

int main(void)
{
    static float did[600];
    int i, n, bars;
    float worst = 0.0f, y0, a, e, most;
    sk_init(&c, 1u, mem);
    check(c.p[2].loop && c.p[3].loop && !c.p[0].loop && !c.p[1].loop, "it starts with the two below going round");
    go(2000);
    qt_do(&c, Q_REC, 1, 0);
    go(500);
    check(c.rec == 1, "it waits for the first turn");
    y0 = c.p[1].now[0];
    qt_do(&c, Q_TURN, 0, -30);
    for (i = 0; i < 600; i++) {          /* a hand on knob 1, down and up again, 1.7 s */
        if (i % 6 == 0)
            qt_do(&c, Q_TURN, 0, i < 150 || i > 400 ? 1 : i < 380 ? -2 : 0);
        go(1);
        did[i] = c.p[0].hand[0];
    }
    qt_do(&c, Q_REC, 0, 0);
    check(c.p[0].loop && !c.p[1].loop && c.p[2].loop, "only the pane the hand was on goes round");
    check(off(c.p[1].now[0], y0) < 0.01f, "the one beside it stands where it stood");
    n = c.p[0].len[c.p[0].side];
    check(n == 600 / (int)QT_EVERY, "the take is as long as the hand was on it");
    check(off(qt_lasts(&c, 0), 4.0f * 600.0f * (float)QT_CTL / P_SR) < 0.05f, "one time round takes four times as long");
    go(40);
    for (i = 40; i < 4 * 480; i++) {     /* (its last sixth leans into its start) */
        go(1);
        e = off(c.p[0].now[0], did[i / 4 > 18 ? i / 4 - 18 : 0]);
        a = off(c.p[0].now[0], did[i / 4]);
        e = a < e ? a : e;
        worst = e > worst ? e : worst;
    }
    printf("     (at most %.3f from what the hand did)\n", (double)worst);
    check(worst < 0.06f, "at a quarter of the speed it is what the hand did");
    qt_do(&c, Q_WAY, 0, QT_ON);
    a = c.p[0].now[0];
    most = 0.0f;
    for (i = 0; i < 4 * 600 * 3; i++) {
        go(1);
        most = off(c.p[0].now[0], a) > most ? off(c.p[0].now[0], a) : most;
        a = c.p[0].now[0];
    }
    check(most < 0.02f, "it never jumps where its end meets its start");
    for (i = 0; i < QT_WAYS * QT_SPEEDS; i++) {
        uint32_t len, p;
        qt_do(&c, Q_WAY, 0, i / QT_SPEEDS);
        qt_do(&c, Q_SPEED, 0, i % QT_SPEEDS);
        len = (uint32_t)n << QT_FRAC;
        for (p = 0; p < 3000; p++) {
            go(1);
            if (c.p[0].pos >= len)
                bad++;
        }
    }
    check(!bad, "every way at every speed stays on the tape");
    qt_do(&c, Q_WAY, 0, QT_ON);
    qt_do(&c, Q_SPEED, 0, QT_QUARTER);
    qt_do(&c, Q_FIT, 1, 0);
    bars = (int)(qt_lasts(&c, 0) * c.v[T_TEMPO] / 240.0f * 1000.0f + 0.5f);
    check(bars % 1000 == 0 && bars > 0, "fitted, it lasts whole bars");
    qt_do(&c, Q_FIT, 0, 0);
    qt_do(&c, Q_UNDO, 0, 0);
    check(!c.p[0].loop, "undo: it had no loop before");
    qt_do(&c, Q_UNDO, 0, 0);
    check(c.p[0].loop && c.p[0].len[c.p[0].side] == n, "undo again: the take is back");
    i = c.p[2].len[c.p[2].side];
    qt_do(&c, Q_REC, 1, 0);
    qt_do(&c, Q_TURN, 4, 5);
    go(1200);
    qt_do(&c, Q_REC, 0, 0);
    check(c.p[2].len[c.p[2].side] == 100, "a loop can be recorded over");
    qt_do(&c, Q_UNDO, 0, 0);
    check(c.p[2].len[c.p[2].side] == i, "and the one before comes back");
    qt_do(&c, Q_REC, 1, 0);
    qt_do(&c, Q_TURN, 1, 5);
    go((int)QT_EVERY * QT_MAX + 10);
    check(!c.rec && c.p[0].len[c.p[0].side] == QT_MAX, "a full tape goes round by itself");
    qt_do(&c, Q_WHAT, 0, T_ROOM);
    qt_do(&c, Q_ERASE, 1, 0);
    a = c.want[T_KLEN];
    qt_do(&c, Q_WHAT, 2, T_KLEN);
    go(50);
    check(off(c.v[T_KLEN], a) < 0.5f, "a still pane given another value takes it from where it is");
    for (n = 1; n <= QT_GROOVES; n++) {  /* in every groove, every part of a pane changes the sound: each value that has a prop, tenth by tenth */
        int p, k, l, same = 0;
        sk_init(&c, 1u, mem);
        sk_deep(&c, T_GROOVE, n);
        qt_do(&c, Q_ERASE, 2, 0);        /* (the two that go round by themselves would move something all the time) */
        qt_do(&c, Q_ERASE, 3, 0);
        for (p = 0; p < QT_PANED; p++) {
            float was[KL_N][K_PROPS];
            int step;
            if (p == T_LTONE)            /* (the pane they are in: a value at its lowest goes the whole way there) */
                qt_do(&c, Q_WHAT, 0, T_KDRIVE);
            qt_do(&c, Q_WHAT, 2, p);
            if (p < T_LTONE || p > T_KTUNE || p == T_HMANY || p == T_HTURN || p == T_VMANY || p == T_VTURN || p == T_PMANY)
                continue;
            for (step = 0; step <= 10; step++) {
                int moved = 0;
                sk_deep(&c, p, 10 * step);
                go(200);
                for (l = 0; l < KL_N; l++)
                    for (k = 0; k < K_PROPS; k++) {
                        float d = off(c.b.lane[l].v[k], was[l][k]);
                        moved |= step && d > 0.005f * was[l][k];
                        was[l][k] = c.b.lane[l].v[k];
                    }
                if (step && !moved) {
                    printf("     (%s: %s does nothing from %d to %d)\n", QT_GROOVE[n - 1].name, SK_PAR[p].name, 10 * step - 10, 10 * step);
                    same++;
                }
            }
        }
        printf("     (%s)\n", QT_GROOVE[n - 1].name);
        check(!same, "every part of every pane does something");
    }
    sk_init(&c, 1u, mem);
    {
        int silent = 0, m;
        float top = 0.0f, low = 1.0f;
        for (m = 0; m < 20; m++) {       /* twenty minutes, a minute at a time */
            e = 0.0f;
            for (i = 0; i < 20671; i++) {
                go(1);
                e += out[0] * out[0] + out[128] * out[128];
            }
            e = p_sqrt(e / 41342.0f);
            top = e > top ? e : top;
            low = e < low ? e : low;
            silent += !(e > 0.02f);
        }
        printf("     (minutes between %.3f and %.3f)\n", (double)low, (double)top);
        check(!silent && top < 0.5f, "twenty minutes alone: never silent, never loud");
    }
    printf(bad ? "FAILED: %d\n" : "the tape: all ok\n", bad);
    return bad != 0;
}
