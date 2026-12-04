#pragma once

#include "render3d.h"

/* Write a 128x128 24bpp BMP from the style canvas.
 *
 * Output uses only 0x000000 and 0xFFFFFF:
 *   - background and R3D_STYLE_GREY -> white
 *   - R3D_STYLE_BLACK -> checkerboard of `checker`-pixel cells
 *   - one-pixel outline around the whole silhouette -> solid black
 *
 * Returns 0 on success. */
int bmp_write_tank(const char *path, const r3d_canvas_t *canvas, int checker);

/* Pack the same black/white frame (checker + outline) into a 1bpp
 * row-major buffer, MSB-first, `stride` bytes per row. */
void bmp_pack_frame(const r3d_canvas_t *canvas, int checker,
                    unsigned char *out, int stride);
