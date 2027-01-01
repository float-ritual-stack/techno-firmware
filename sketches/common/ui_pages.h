/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/ui_pages.h - the pages a button goes through. Include it after the toy's PAGE[NPAGE], whose rows have a sect. */
#pragma once

static int pages(int s, int *first)      /* how many a button has */
{
    int i, n = 0;
    for (i = 0; i < NPAGE; i++)
        if (PAGE[i].sect == s && !n++)
            *first = i;
    return n;
}
