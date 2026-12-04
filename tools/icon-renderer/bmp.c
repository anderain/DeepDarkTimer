#include "bmp.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define BMP_HEADER_SIZE 54

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static bool is_shape(const r3d_canvas_t *canvas, int x, int y)
{
    if (x < 0 || x >= R3D_W || y < 0 || y >= R3D_H) {
        return false;
    }
    return canvas->face[y * R3D_W + x] != R3D_STYLE_BG;
}

/* 8-neighbour outline around the whole tank silhouette.  Only background
 * pixels are marked, so the material pattern is never overwritten. */
static bool is_outline(const r3d_canvas_t *canvas, int x, int y)
{
    if (is_shape(canvas, x, y)) {
        return false;
    }
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            if ((dx != 0 || dy != 0) && is_shape(canvas, x + dx, y + dy)) {
                return true;
            }
        }
    }
    return false;
}

static bool output_is_black(const r3d_canvas_t *canvas, int x, int y,
                            int checker)
{
    if (is_outline(canvas, x, y)) {
        return true;
    }

    const uint8_t style = canvas->face[y * R3D_W + x];
    if (style == R3D_STYLE_BLACK) {
        const int n = (checker > 0) ? checker : 1;
        return (((x / n) + (y / n)) & 1) != 0;
    }

    /* Background and the grey/red material are plain white. */
    return false;
}

int bmp_write_tank(const char *path, const r3d_canvas_t *canvas, int checker)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", path);
        return 1;
    }

    const int w = R3D_W;
    const int h = R3D_H;
    const int row_bytes = w * 3;
    const int pad = (4 - (row_bytes % 4)) % 4;
    const uint32_t data_size = (uint32_t)(row_bytes + pad) * (uint32_t)h;
    const uint32_t file_size = BMP_HEADER_SIZE + data_size;

    uint8_t hdr[BMP_HEADER_SIZE] = { 0 };
    hdr[0] = 'B';
    hdr[1] = 'M';
    put_u32(&hdr[2], file_size);
    put_u32(&hdr[10], BMP_HEADER_SIZE);
    put_u32(&hdr[14], 40);
    put_u32(&hdr[18], (uint32_t)w);
    put_u32(&hdr[22], (uint32_t)h);
    put_u16(&hdr[26], 1);
    put_u16(&hdr[28], 24);
    put_u32(&hdr[34], data_size);
    fwrite(hdr, 1, sizeof(hdr), f);

    uint8_t row[R3D_W * 3];
    static const uint8_t zero_pad[3] = { 0 };

    for (int y = h - 1; y >= 0; y--) {
        for (int x = 0; x < w; x++) {
            const uint8_t v = output_is_black(canvas, x, y, checker)
                                  ? 0x00
                                  : 0xFF;
            row[x * 3 + 0] = v;
            row[x * 3 + 1] = v;
            row[x * 3 + 2] = v;
        }
        fwrite(row, 1, (size_t)row_bytes, f);
        if (pad > 0) {
            fwrite(zero_pad, 1, (size_t)pad, f);
        }
    }

    if (fclose(f) != 0) {
        fprintf(stderr, "failed to close %s\n", path);
        return 1;
    }
    return 0;
}

void bmp_pack_frame(const r3d_canvas_t *canvas, int checker,
                    unsigned char *out, int stride)
{
    memset(out, 0, (size_t)stride * R3D_H);
    for (int y = 0; y < R3D_H; y++) {
        for (int x = 0; x < R3D_W; x++) {
            if (output_is_black(canvas, x, y, checker)) {
                out[y * stride + (x >> 3)] |= (unsigned char)(0x80 >> (x & 7));
            }
        }
    }
}
