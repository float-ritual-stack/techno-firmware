/* SPDX-License-Identifier: MPL-2.0 */
/* TENEMENT's HABITS: what a sound does now and then with its own hits (parts/k_when.h). Part of the take, sound by sound; every take comes
 * with 0, as written. A habit moves neither the pattern nor any dial: OCT- and OCT+ bring back what was there, as with any other.
 *                 clock     pass of  which   rest  echo        room        gone out hands stands */
#ifndef HABITS_H
#define HABITS_H
#include "core.h"

const tn_habit TN_HABIT[TN_HABITS] = {
    { "AS WRITTEN", "EVERY HIT AS THE PATTERN HAS IT", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } },
    { "ECHO TAKES IT", "THE ECHO PLAYS A HIT, IF IT HAS THE SAME NOTE", { KW_LAP, 1, 1, KW_ALL, 4, 0, 0, 0, 0, 0, 1 } },
    { "THROW", "ONE HIT IN EIGHT BARS GOES INTO THE ECHO", { KW_BAR, 8, 8, KW_ONE, 0, KW_X(9.0f), 0, 0, 0, 0, 0 } },
    { "NEXT DOOR", "EVERY FIFTH HIT IS ONLY HEARD IN THE ROOM", { KW_HIT, 5, 5, KW_ONE, 0, KW_X(0.0f), KW_X(3.5f), 1, 0, 0, 0 } },
    { "THIRD OF 8", "THE THIRD TIME ROUND OF EIGHT IS FURTHER OFF", { KW_LAP, 3, 8, KW_ALL, 0, KW_X(2.5f), KW_X(3.0f), 0, 0, 0, 0 } },
    { "WALKS IN", "THE FIRST HIT WHEN IT COMES IN IS THROWN", { KW_FIRST, 1, 1, KW_ONE, 8, KW_X(9.0f), KW_X(2.5f), 0, 0, 0, 0 } },
    { "SITS OUT", "EVERY FOURTH TIME ROUND IT IS QUIET", { KW_LAP, 4, 4, KW_ALL, 0, 0, 0, 0, 1, 0, 0 } },
    { "FOUR HANDS", "FOUR HANDS TAKE TURNS, A HIT EACH", { 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0 } },
};
#endif
