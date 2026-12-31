/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's other table: who may move a sound just now. modes.h says what a mode lets move by itself; this says what stops that, or lets it go on
 * all the same, whatever the mode. One row for each thing that can be so, and the rows are in the order in which they win: for each kind of
 * movement, the first row that is so and says something about it decides. No row does: it may. (tn_lets)
 *
 *                     turns   once   loops   small   places   sway
 *   SOLO in NOODLE     no      no     no      no      no       no      as it was heard, and only your hand moves it (LIVE: no such row, all goes on)
 *   a HAND on a dial   no                                              no other loop comes while you turn
 *   REC                no                      no                      the loop you record into stays the one that goes round
 *   ERASE                                      no
 *   PIN                no                                              this loop stays
 *   LOOPS WAIT         no      no     no
 *   AGAIN                                              yes      no      what changed in those bars does, whatever STAY says
 *   STAY                                               no       no
 *   a CATCH                                    no      no       no      it has the whole kit already
 *
 * SOLO holds what comes from outside at where it was, it does not take it away: the loops' dials (the four big ones too, so what FOG does to a FADE stands with
 * it), the presets they put in, how far a sound leans. A key a loop held down is let go. The sound's own voice, envelope, LFO and pattern go on, and the kick
 * nobody hears that a DROWNED lives by. Where a turn goes in a solo: into the sound, and it stays when the solo is over; with REC lit, into the open loop.
 *
 * And who has a dial, when more than one wants it, the later over the earlier: the preset, the sway, the loops (they add up), one that came ONCE, a hand (HW_).
 * Included by core.h; the engine, the phone page and tests/who_test.c read the same rows. */
#ifndef TN_WHO_H
#define TN_WHO_H

enum { WM_TURN = 1, WM_ONCE = 2, WM_LOOP = 4, WM_SMALL = 8, WM_PLACE = 16, WM_SWAY = 32, WM_ALL = 63 };
/* what moves: another loop has its turn; a ONCE comes by itself; what the loops recorded (dials, presets, keys); the small loops; which sounds play, and how far they stray; the big dials' sway */
enum { WHO_SOLO, WHO_HAND, WHO_REC, WHO_ERASE, WHO_PIN, WHO_WAIT, WHO_AGAIN, WHO_STAY, WHO_CATCH, WHO_N };
enum { HW_LOOP = 1, HW_ONCE = 2, HW_HAND = 3 };

typedef struct { const char *name; uint8_t stops, lets; } tn_who_row;
static const tn_who_row TN_WHO[WHO_N] = {
    [WHO_SOLO]  = { "SOLO IN NOODLE", WM_ALL, 0 },
    [WHO_HAND]  = { "A HAND", WM_TURN, 0 },
    [WHO_REC]   = { "REC", WM_TURN | WM_SMALL, 0 },
    [WHO_ERASE] = { "ERASE", WM_SMALL, 0 },
    [WHO_PIN]   = { "PIN", WM_TURN, 0 },
    [WHO_WAIT]  = { "LOOPS WAIT", WM_TURN | WM_ONCE | WM_LOOP, 0 },
    [WHO_AGAIN] = { "AGAIN", WM_SWAY, WM_PLACE },
    [WHO_STAY]  = { "STAY", WM_PLACE | WM_SWAY, 0 },
    [WHO_CATCH] = { "A CATCH", WM_SMALL | WM_PLACE | WM_SWAY, 0 },
};

static inline int tn_who_is(const sk_core *c, int who)   /* is that so now */
{
    const hd_state *h = &c->hands;
    int i;
    switch (who) {
    case WHO_SOLO: return c->alone && !c->goes_on && TN_STATE[c->state].mode == M_NOO;
    case WHO_HAND: for (i = 0; i < HD_HANDS; i++) if (h->hand[i].on) return 1; return 0;
    case WHO_REC: return h->rec != 0;
    case WHO_ERASE: return h->erase != 0;
    case WHO_PIN: return h->pin != 0;
    case WHO_WAIT: return h->s.wait != 0;
    case WHO_AGAIN: return c->again != 0;
    case WHO_STAY: return c->still != 0;
    default: return TN_LED(c) != 0;
    }
}
static inline int tn_who_says(uint32_t so, int what)   /* the rows that are so, a bit each: may that move */
{
    int i;
    for (i = 0; i < WHO_N; i++)
        if (so >> i & 1u && (TN_WHO[i].stops | TN_WHO[i].lets) & what) return (TN_WHO[i].lets & what) != 0;
    return 1;
}
static inline int tn_lets(const sk_core *c, int what)   /* the same, now */
{
    int i;
    for (i = 0; i < WHO_N; i++)
        if ((TN_WHO[i].stops | TN_WHO[i].lets) & what && tn_who_is(c, i)) return (TN_WHO[i].lets & what) != 0;
    return 1;
}
/* SOLO in NOODLE: all stands as it was heard, and what a hand does is there. (Once, though, for a loop or a preset that a hand has just asked for: pass) */
static inline int tn_stands_still(const sk_core *c) { return !c->hands.pass && tn_who_is(c, WHO_SOLO); }
#endif
