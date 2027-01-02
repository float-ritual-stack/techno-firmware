/* SPDX-License-Identifier: MPL-2.0 */
/* PRISM shares THUMBS' clock, voices, kits and cube. A mute remains a mute under a held bend. */
#define THUMBS_3D
#define THUMBS_STRICT_MUTE
#include "../thumbs/page.c"

/* The display asks the same planner as the audio. Snake changes orientation between faces;
 * a generic 4x4 icon would draw the wrong route on five of them. Pure metadata, no clock changes. */
int OUT(th_route_cell)(int way, int sides, int face, int index)
{
    pl_choice c;
    int beat, k, n, seen = 0;
    if (way < 0 || way >= WY_N || sides < 0 || sides >= SD_N || face < 0 || face >= CF_N || index < 0 || index >= 16) return -1;
    c = (pl_choice){ (uint8_t)way, (uint8_t)sides, 0, 0 };
    for (beat = 0; beat < PL_BEATS[sides]; beat++) for (k = 0; k < 4; k++) for (n = 0; n < PL_TILES[sides]; n++) {
        const int cell = pl_cell(&c, beat, k, n);
        if (cell / 16 == face && seen++ == index) return cell & 15;
    }
    return -1;
}
