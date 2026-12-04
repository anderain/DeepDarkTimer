#pragma once

#include <stdint.h>

#include "hal.h"

/*
 * Portable drawing primitives on the 2bpp app framebuffer
 * (320 x 180, APP_PITCH bytes per row, MSB-first nibble pairs).
 *
 * Colour c: 0 = white, 1 = light grey, 2 = dark grey, 3 = black
 * (COL_* aliases in hal.h; the GFX_* names are kept short for callsites).
 */

#define GFX_WHITE       COL_WHITE
#define GFX_GREY_LIGHT  COL_GREY_LIGHT
#define GFX_GREY_DARK   COL_GREY_DARK
#define GFX_BLACK       COL_BLACK

/* Set one logical pixel to a colour 0..3.  Out-of-range coordinates
 * are silently ignored. */
void gfx_put_pixel(uint8_t *fb, int x, int y, int c);

/* Optional clipping rectangle for subsequent drawing calls.  Coordinates
 * are inclusive and clamped to the logical screen. */
void gfx_set_clip(int x0, int y0, int x1, int y1);
void gfx_clear_clip(void);

/* Fill the inclusive rectangle [x0..x1] x [y0..y1]. */
void gfx_fill_rect(uint8_t *fb, int x0, int y0, int x1, int y1, int c);

/* Bresenham line from (x0,y0) to (x1,y1), both endpoints drawn. */
void gfx_draw_line(uint8_t *fb, int x0, int y0, int x1, int y1, int c);

/*
 * Small 4x6 "thumb" font (Tom Thumb, 203 glyphs 0x20..0xEA) for captions
 * and hints.  Transparent background, fixed 5 px advance, no scaling.
 *
 * The main 12px text interface lives in fusion_text.h.
 */
void gfx_draw_mini_char(uint8_t *fb, int x, int y, unsigned char ch, int c);
void gfx_draw_mini_text(uint8_t *fb, int x, int y, const char *s, int c);
