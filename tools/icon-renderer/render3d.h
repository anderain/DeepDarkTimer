#pragma once

#include <stdint.h>

/*
 * Small software 3D rasteriser: a 128x128 style canvas plus an
 * inverse-depth Z buffer.  Meshes are flat-filled triangles; the Z
 * buffer resolves overlapping triangles.
 *
 * The cylinder generator is parameterised by side count, so the tank's
 * edge count can be changed without touching the geometry code.
 */

#define R3D_W 128
#define R3D_H 128

#define R3D_MAX_VERTS 512
#define R3D_MAX_TRIS  1024

#define R3D_STYLE_BG    0
#define R3D_STYLE_GREY  1
#define R3D_STYLE_BLACK 2

typedef struct {
    float x, y, z;
} r3d_vertex_t;

typedef struct {
    uint16_t a, b, c;
    uint8_t  style;
} r3d_tri_t;

typedef struct {
    r3d_vertex_t verts[R3D_MAX_VERTS];
    r3d_tri_t    tris[R3D_MAX_TRIS];
    int          nverts;
    int          ntris;
} r3d_mesh_t;

typedef struct {
    uint8_t  face[R3D_W * R3D_H];   /* 0 = background, 1..2 = style */
    uint16_t depth[R3D_W * R3D_H];  /* inverse depth; larger = nearer */
} r3d_canvas_t;

/* Reset the style canvas to background and the depth buffer to far. */
void r3d_clear(r3d_canvas_t *canvas);

void r3d_mesh_clear(r3d_mesh_t *mesh);

/* Append an upright cylinder (or N-sided prism) along the Z axis.
 * `sides` controls the cross-section edge count; it is not hard-coded. */
void r3d_mesh_add_cylinder(r3d_mesh_t *mesh, int sides,
                           float radius, float z0, float z1,
                           uint8_t style);

/* Build the multi-layer developing-tank mesh (static, Z-up). */
void r3d_build_tank(r3d_mesh_t *mesh, int sides);

/* Rotate the whole mesh around X by `rot_x_deg`, then project it with
 * the current PzCamera state.  The camera is fixed by the caller. */
void r3d_draw_mesh(r3d_canvas_t *canvas, const r3d_mesh_t *mesh,
                   float rot_x_deg);
