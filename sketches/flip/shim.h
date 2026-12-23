/* SPDX-License-Identifier: MPL-2.0 */
/* The platform as a scene's app sees it. Its drawing goes through FLIP (app.c), which takes the rows that carry nothing out of it
 * and puts the tabs over it; its buttons and knobs come from there too, less the ones that are FLIP's. Included after the scene's app.h */
#ifndef SHIM_H
#define SHIM_H
#include "plat.h"
#include "scene.h"
#ifdef PLAT_HOST
#include <stdio.h>
#include <string.h>
#endif

typedef struct fl_font felucca_font_t;   /* (only ever pointed at) */
enum { FL_FONT_T, FL_FONT_XS, FL_FONT_B, FL_FONT_M };
const felucca_font_t *fs_font(int which);
#define FONT_T (*fs_font(FL_FONT_T))
#define FONT_XS (*fs_font(FL_FONT_XS))
#define FONT_B (*fs_font(FL_FONT_B))
#define FONT_M (*fs_font(FL_FONT_M))
extern uint16_t *const fs_px;
#define cv_px fs_px
extern const uint16_t *const fs_pal;
#define C_LINE fs_pal[0]
#define C_DIM fs_pal[1]
#define C_GRAY fs_pal[2]
#define C_AMB fs_pal[3]
#define C_HI fs_pal[4]
#define C_BLACK 0x0000u
#define C_WHITE 0xFFFFu
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
static inline uint16_t swap16(uint32_t c) { return (uint16_t)(((c >> 8) & 0xFFu) | ((c & 0xFFu) << 8)); }
uint32_t fs_h(void);
#define cv_h fs_h()
void fs_begin(uint32_t w, uint32_t h, uint16_t bg);
void fs_blit(uint32_t x, uint32_t y);
void fs_pset(int32_t x, int32_t y, uint16_t c);
void fs_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c);
void fs_line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c);
int32_t fs_text(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c);
int32_t fs_text_w(const felucca_font_t *f, const char *s);
#define cv_begin fs_begin
#define cv_blit fs_blit
#define cv_pset fs_pset
#define cv_rect fs_rect
#define cv_line fs_line
#define cv_text fs_text
#define text_w fs_text_w
#define lcd_fill(x, y, w, h, c) ((void)0)   /* (a scene does not clear the screen as it starts: FLIP has) */
#define ANN_NOW 1u
int fs_ann_on(void);
void fs_ann_say(const char *a, const char *b, uint32_t flags);
#define ann_on fs_ann_on
#define ann_say fs_ann_say
#define ann_tick(now) ((void)(now))      /* (FLIP's frame has done it) */

uint32_t fs_buttons(void);
uint32_t fs_keys(void);
int32_t fs_enc(int role);
void fs_lights(uint32_t buttons, uint32_t keys, uint32_t dim_buttons, uint32_t dim_keys, int glow);
void fs_leds(uint32_t buttons, uint32_t keys);
#define plat_buttons fs_buttons
#define plat_keys fs_keys
#define plat_enc fs_enc
#define plat_lights fs_lights
#define plat_leds fs_leds
/* each scene's sounds in a place of their own: SCENE_OBJ is its first object in app.h's map */
#define plat_store_size(o) (plat_store_size)((o) + SCENE_OBJ)
#define plat_store_load(o, p, n) (plat_store_load)((o) + SCENE_OBJ, p, n)
#define plat_store_save(o, p, n) (plat_store_save)((o) + SCENE_OBJ, p, n)
#endif
