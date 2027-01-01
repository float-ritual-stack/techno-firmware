/* SPDX-License-Identifier: MPL-2.0 */
/* sketches/common/ui_note.h - the note line: what a hand is told. Include it after the toy's `ui`, which has note[], note_at and redraw. */
#pragma once

static void note(const char *a, const char *b)   /* a may be ui.note itself. Together no longer than ui.note, less one */
{
    put_s(put_s(ui.note, a), b);
    ui.note_at = plat_ms();
    ui.redraw = 1;
    app_say(ui.note, "");
}

static inline void note_n(const char *a, int n)
{
    char t[12];
    put_n(t, n, 0);
    note(a, t);
}

static void input(void);                 /* the toy's: everything the hands did since the last frame */
void app_input_only(void) { input(); }
