/* SPDX-License-Identifier: MPL-2.0 */
/* pocket/thumbs3d/owner.h - who may change what in the sound, and who wins. One place: what wants an exception gets a row here, and no `if` elsewhere.
 *
 *   WHEN a hit plays     a FINGER on that row, WRECK while it is held, SOLVE, UNDO, DRIFT: in that order, row by row (ow_wins). DRIFT only has the rows
 *                        that were flicked. The bar itself is the clock's, and the kick is outside the cube: nobody moves it
 *   WHICH sound          a hand: the last sound or kit it picked. Else the one the cube came with
 *   LEVEL                as made, and what a hand added. The kick dips the others for a moment (the kit's duck), and nothing else touches it
 *   BEND                 the thumb on the sound, and what is drawn on that tile: they add up, and the drawing lasts that one hit
 *   MUTE                 a hand. It wins over the level, except while a thumb is bending that sound
 *   ECHO, ROOM           each sound sends its own share. What one sends, no other can change
 *   SOUND INTO SOUND     one only: the kick shakes a loose METAL. OW_SHAKE is how much; none when Metal has no hits, or the kick is off.
 *                        (At THUMBS' own 0.2 a BIG DUCT was 15 dB louder for the kick than its hits are, and a hand on Metal wasn't what was heard)
 *
 * pocket/thumbs3d/tests/plan.mjs plays and listens whether it is so. */
#ifndef OWNER_H
#define OWNER_H

typedef enum { OW_FINGER, OW_WRECK, OW_SOLVE, OW_UNDO, OW_DRIFT, OW_N } ow_who;   /* in the order in which they win */
#define OW_SHAKE 0.004f

/* at: who is at a row just now, a bit each. May `who` move it? */
static inline int ow_wins(unsigned at, ow_who who) { return !(at & ((1u << who) - 1u)); }
#endif
