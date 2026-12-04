#pragma once

#include <stdint.h>

#define FUSION_TEXT_HEIGHT 12

/* Width in pixels of a UTF-8 string rendered with the Fusion Pixel 12px
 * font.  ASCII is proportional; the supported CJK glyphs are 12 px. */
int fusion_text_width(const char *utf8);

/* Draw a UTF-8 string at (x, y) (top-left of the 12 px line) and return
 * the advance width.  Unknown glyphs advance without drawing. */
int fusion_draw_text(uint8_t *fb, int x, int y, const char *utf8, int color);

/*
 * Glyph-index text.
 *
 * Chinese UI strings are arrays of ids from app/fusion_glyphs.h
 * (FUSION_G_XIAN, ...), never UTF-8: the app does no codepoint lookup
 * and stores one byte per character.  Every CJK glyph is 12x12.
 */

#define FUSION_GLYPH_WIDTH 12

int fusion_glyph_index_width(int index);
int fusion_draw_glyph_index(uint8_t *fb, int x, int y, int index, int color);
int fusion_index_text_width(const uint8_t *indices, int count);
int fusion_draw_index_text(uint8_t *fb, int x, int y, const uint8_t *indices,
                           int count, int color);
