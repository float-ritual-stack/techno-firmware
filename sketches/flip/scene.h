/* SPDX-License-Identifier: MPL-2.0 */
/* What FLIP needs to know of a scene. A scene is a whole sketch, its core and its app untouched; scene_NAME_app.c holds the
 * little that is written here, beside the app's own statics. To add one: its folder's name in SCENES, two files like
 * scene_woe_core.c and scene_woe_app.c, a line in SCENE[] and one in APP_STORE_MAP (app.h, app.c), its units in fm1.toml. */
#ifndef SCENE_H
#define SCENE_H
#include <stdint.h>

#define FL_FULL 8300000.0f               /* a sketch's app_render at MASTER 4096: this is full scale */
#define SCENE_FAR 0xFFFFFFFFu
#define FL_LO 70                         /* the tempos that all of them can play, BPM */
#define FL_HI 140

typedef struct {
    const char *name;                    /* on the tab: capitals */
    uint8_t rgb[3], palette;
    float level;                         /* how much of it FLIP lets out, so that a flip does not jump: the quietest, WOE, is 1 */
    uint8_t wrecks;                      /* 1: holding REC breaks it by itself; 0: FLIP does it */
    const uint8_t *drop;                 /* FL_STRIP rows of its screen that carry nothing: they make room for the tabs */
    /* the main loop's */
    void (*init)(void);
    void (*ui_init)(void);
    void (*frame)(void);
    void (*input)(void);
    void (*enter)(uint32_t buttons, uint32_t keys);   /* the hands come to it; what is down already is not a press */
    void (*leave)(void);                 /* they go */
    void (*rec)(int on);                 /* REC held, let go: only where wrecks is 0 */
    void (*where)(char *b);              /* what is open, 14 letters at most, when its own screen does not say it; else "" */
    int (*expect)(const char *what, int *got);
    /* the audio interrupt's */
    void (*panic)(void);
    void (*render)(int32_t *lr, uint32_t n, uint32_t master);
    uint32_t (*to_line)(int beats);      /* how many samples until its next beat (1) or bar (4) begins; SCENE_FAR: not within a 16th */
    void (*from_bar)(void);              /* the next sample it renders is the first of its next bar */
    int (*tempo)(void);
    void (*set_tempo)(int bpm);
    int (*key)(void);                    /* 0 C .. 11 B */
    void (*set_key)(int k);              /* there by the shorter way */
} scene;

/* k semitones from one key to another, the shorter way: -5..6 */
static inline int fl_way(int from, int to)
{
    int d = ((to - from) % 12 + 12) % 12;
    return d > 6 ? d - 12 : d;
}

extern const scene SCENE_GNOMON, SCENE_WOE, SCENE_SINEWALL;
#endif
