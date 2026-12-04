#include "fusion_text.h"

#include <stdbool.h>
#include <stdint.h>

#include "fusion_font.h"
#include "gfx.h"

static uint32_t utf8_next(const char **text)
{
    const unsigned char *s = (const unsigned char *)*text;
    uint32_t cp;

    if (s[0] < 0x80) {
        cp = s[0];
        *text += 1;
    } else if ((s[0] & 0xE0) == 0xC0 && s[1] != 0) {
        cp = ((uint32_t)(s[0] & 0x1F) << 6) | (uint32_t)(s[1] & 0x3F);
        *text += 2;
    } else if ((s[0] & 0xF0) == 0xE0 && s[1] != 0 && s[2] != 0) {
        cp = ((uint32_t)(s[0] & 0x0F) << 12) |
             ((uint32_t)(s[1] & 0x3F) << 6) |
             (uint32_t)(s[2] & 0x3F);
        *text += 3;
    } else if ((s[0] & 0xF8) == 0xF0 && s[1] != 0 && s[2] != 0 && s[3] != 0) {
        cp = ((uint32_t)(s[0] & 0x07) << 18) |
             ((uint32_t)(s[1] & 0x3F) << 12) |
             ((uint32_t)(s[2] & 0x3F) << 6) |
             (uint32_t)(s[3] & 0x3F);
        *text += 4;
    } else {
        cp = 0xFFFD;
        *text += 1;
    }

    return cp;
}

static int eng_index(uint32_t cp)
{
    if (cp < FUSION_FONT_ENG_FIRST || cp > FUSION_FONT_ENG_LAST) {
        return -1;
    }
    return (int)(cp - FUSION_FONT_ENG_FIRST);
}

static int eng_offset(int index)
{
    int offset = 0;
    for (int i = 0; i < index; i++) {
        offset += ((FUSION_FONT_ENG_WIDTH[i] + 7) >> 3) * FUSION_FONT_HEIGHT;
    }
    return offset;
}

static int chs_index(uint32_t cp)
{
    for (int i = 0; i < FUSION_FONT_CHS_COUNT; i++) {
        if (FUSION_FONT_CHS_CODEPOINTS[i] == cp) {
            return i;
        }
    }
    return -1;
}

static int glyph_width(uint32_t cp)
{
    const int e = eng_index(cp);
    if (e >= 0) {
        return FUSION_FONT_ENG_WIDTH[e];
    }
    if (chs_index(cp) >= 0) {
        return 12;
    }
    return 6;
}

static void draw_eng_glyph(uint8_t *fb, int x, int y, int index, int color)
{
    const int width = FUSION_FONT_ENG_WIDTH[index];
    const int stride = (width + 7) >> 3;
    const unsigned char *data = FUSION_FONT_ENG + eng_offset(index);

    for (int row = 0; row < FUSION_FONT_HEIGHT; row++) {
        for (int col = 0; col < width; col++) {
            if (data[row * stride + (col >> 3)] & (0x80 >> (col & 7))) {
                gfx_put_pixel(fb, x + col, y + row, color);
            }
        }
    }
}

static void draw_chs_glyph(uint8_t *fb, int x, int y, int index, int color)
{
    const unsigned char *data = FUSION_FONT_CHS + index * 24;

    for (int row = 0; row < 12; row++) {
        for (int col = 0; col < 12; col++) {
            if (data[row * 2 + (col >> 3)] & (0x80 >> (col & 7))) {
                gfx_put_pixel(fb, x + col, y + row, color);
            }
        }
    }
}

int fusion_text_width(const char *utf8)
{
    int width = 0;

    while (*utf8 != '\0') {
        const uint32_t cp = utf8_next(&utf8);
        width += glyph_width(cp);
    }
    return width;
}

int fusion_draw_text(uint8_t *fb, int x, int y, const char *utf8, int color)
{
    int cx = x;

    while (*utf8 != '\0') {
        const uint32_t cp = utf8_next(&utf8);
        const int e = eng_index(cp);

        if (e >= 0) {
            draw_eng_glyph(fb, cx, y, e, color);
        } else {
            const int c = chs_index(cp);
            if (c >= 0) {
                draw_chs_glyph(fb, cx, y, c, color);
            }
        }

        cx += glyph_width(cp);
    }

    return cx - x;
}

/* ── Glyph-index text ──────────────────────────────────────────────────── */

int fusion_glyph_index_width(int index)
{
    if (index < 0 || index >= FUSION_FONT_CHS_COUNT) {
        return FUSION_GLYPH_WIDTH;
    }
    return FUSION_GLYPH_WIDTH;
}

int fusion_draw_glyph_index(uint8_t *fb, int x, int y, int index, int color)
{
    if (index < 0 || index >= FUSION_FONT_CHS_COUNT) {
        return 0;
    }

    draw_chs_glyph(fb, x, y, index, color);
    return FUSION_GLYPH_WIDTH;
}

int fusion_index_text_width(const uint8_t *indices, int count)
{
    if (indices == NULL || count <= 0) {
        return 0;
    }
    return count * FUSION_GLYPH_WIDTH;
}

int fusion_draw_index_text(uint8_t *fb, int x, int y, const uint8_t *indices,
                           int count, int color)
{
    int cx = x;

    if (indices == NULL) {
        return 0;
    }

    for (int i = 0; i < count; i++) {
        fusion_draw_glyph_index(fb, cx, y, (int)indices[i], color);
        cx += FUSION_GLYPH_WIDTH;
    }

    return cx - x;
}
