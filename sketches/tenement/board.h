/* SPDX-License-Identifier: MPL-2.0 */
/* DEPARTURES' board: a row a sound. What each row says is worked out here, once, for the FM-1's screen (world.h) and the phone's
 * (pocket/tenement/web.c, worlds.js): the name, the letter it is at, what became of it. app.c includes this before world.h. */
#ifndef TN_BOARD_H
#define TN_BOARD_H

#define BOARD_CELLS 14                   /* the longest name on it */

static const char *board_name(int l)     /* the kick is no train: it is the clock, a letter a beat */
{
    return l ? K_PHRASE[core.b.lane[l].phrase].name : LANE[KL_FLOOR];
}

static int board_letter(int l, int *hit) /* the letter it is at now, or -1; hit: that one sounds */
{
    const k_lane *q = &core.b.lane[l];
    uint32_t n = core.b.step ? core.b.step - 1u : 0u;
    k_read_t o;
    if (!l) {
        *hit = 1;
        return (int)(n / 4u % 4u);
    }
    if (!k_lane_read(q, l, n, &o)) {     /* (between two announcements) */
        *hit = 0;
        return -1;
    }
    *hit = k_is_hit(k_written(&K_PHRASE[q->phrase], k_length(&K_PHRASE[q->phrase]), &q->how, o.at));
    return o.at < BOARD_CELLS && core.b.step ? o.at : -1;
}

static float board_here(int l)           /* 1: it stands on the board, 0: its cards are blank */
{
    float in = 1.0f - core.away[l];
    if (core.alone == l + 1)
        return 1.0f;
    return l && core.d[l].in < in ? core.d[l].in : in;
}

static const char *board_says(char *t, int l)
{
    const k_lane *q = &core.b.lane[l];
    if (core.alone)
        return core.alone == l + 1 ? "SOLO" : "HELD";
    if (core.mute >> l & 1)
        return core.away[l] < 0.95f ? "LEAVING" : l ? "LEFT" : "OFF";
    if (!l) {
        put_s(put_n(t, (int32_t)(core.b.bpm + 0.5f), 0), " BPM");
        return t;
    }
    if (is_away(l))
        return board_here(l) > 0.05f ? "LEAVING" : "NOT YET";
    if (q->stuck)
        return "STUCK";
    if (q->late > 0.03f) {
        put_n(put_s(t, "LATE "), (int32_t)(q->late * 105.263f + 0.5f), 0);
        return t;
    }
    return core.near[l] < 0.35f ? "FAR OFF" : "ON TIME";
}
#endif
