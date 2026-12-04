#include "render3d.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#include "projection.h"

/* Projected vertex scratch.  Static so the ~6 KB stays off the stack. */
static float s_proj_x[R3D_MAX_VERTS];
static float s_proj_y[R3D_MAX_VERTS];
static float s_proj_iz[R3D_MAX_VERTS];

#define R3D_DEPTH_SCALE 4096.0f

static uint16_t depth_from_invz(float inv_z)
{
    if (inv_z <= 0.0f) {
        return 0;
    }
    const float d = inv_z * R3D_DEPTH_SCALE;
    if (d >= 65535.0f) {
        return 65535u;
    }
    return (uint16_t)(d + 0.5f);
}

/* Signed edge function; the sign convention is consistent for all three
 * edges, so either triangle winding works. */
static float edge(float ax, float ay, float bx, float by, float px, float py)
{
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

static void raster_triangle(r3d_canvas_t *canvas,
                            const float vx[3], const float vy[3],
                            const float invz[3], uint8_t style)
{
    const float area = edge(vx[0], vy[0], vx[1], vy[1], vx[2], vy[2]);
    if (fabsf(area) < 1e-6f) {
        return;
    }

    float min_x = fminf(vx[0], fminf(vx[1], vx[2]));
    float max_x = fmaxf(vx[0], fmaxf(vx[1], vx[2]));
    float min_y = fminf(vy[0], fminf(vy[1], vy[2]));
    float max_y = fmaxf(vy[0], fmaxf(vy[1], vy[2]));

    int x0 = (int)floorf(min_x);
    int x1 = (int)ceilf(max_x);
    int y0 = (int)floorf(min_y);
    int y1 = (int)ceilf(max_y);

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= R3D_W) x1 = R3D_W - 1;
    if (y1 >= R3D_H) y1 = R3D_H - 1;
    if (x0 > x1 || y0 > y1) {
        return;
    }

    for (int y = y0; y <= y1; y++) {
        const float py = (float)y + 0.5f;
        for (int x = x0; x <= x1; x++) {
            const float px = (float)x + 0.5f;

            const float w0 = edge(vx[1], vy[1], vx[2], vy[2], px, py);
            const float w1 = edge(vx[2], vy[2], vx[0], vy[0], px, py);
            const float w2 = edge(vx[0], vy[0], vx[1], vy[1], px, py);

            const bool inside =
                (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f) ||
                (w0 <= 0.0f && w1 <= 0.0f && w2 <= 0.0f);
            if (!inside) {
                continue;
            }

            const float z = (w0 * invz[0] + w1 * invz[1] +
                             w2 * invz[2]) / area;
            if (z <= 0.0f) {
                continue;
            }

            const uint16_t d = depth_from_invz(z);
            const int idx = y * R3D_W + x;
            if (d > canvas->depth[idx]) {
                canvas->depth[idx] = d;
                canvas->face[idx] = style;
            }
        }
    }
}

void r3d_clear(r3d_canvas_t *canvas)
{
    memset(canvas->face, R3D_STYLE_BG, sizeof(canvas->face));
    memset(canvas->depth, 0, sizeof(canvas->depth));
}

void r3d_mesh_clear(r3d_mesh_t *mesh)
{
    mesh->nverts = 0;
    mesh->ntris = 0;
}

static void add_tri(r3d_mesh_t *mesh, int a, int b, int c, uint8_t style)
{
    if (mesh->ntris >= R3D_MAX_TRIS) {
        return;
    }
    r3d_tri_t *t = &mesh->tris[mesh->ntris++];
    t->a = (uint16_t)a;
    t->b = (uint16_t)b;
    t->c = (uint16_t)c;
    t->style = style;
}

void r3d_mesh_add_cylinder(r3d_mesh_t *mesh, int sides,
                           float radius, float z0, float z1,
                           uint8_t style)
{
    if (mesh == NULL || sides < 3) {
        return;
    }
    if (mesh->nverts + 2 * sides + 2 > R3D_MAX_VERTS) {
        return;
    }
    if (mesh->ntris + 4 * sides > R3D_MAX_TRIS) {
        return;
    }

    const int base = mesh->nverts;
    const int bottom_center = base + 2 * sides;
    const int top_center = bottom_center + 1;

    for (int i = 0; i < sides; i++) {
        const float a = (2.0f * PZ_PI * (float)i) / (float)sides;
        const float x = radius * cosf(a);
        const float y = radius * sinf(a);

        mesh->verts[base + i] = (r3d_vertex_t){ x, y, z0 };
        mesh->verts[base + sides + i] = (r3d_vertex_t){ x, y, z1 };
    }
    mesh->verts[bottom_center] = (r3d_vertex_t){ 0.0f, 0.0f, z0 };
    mesh->verts[top_center] = (r3d_vertex_t){ 0.0f, 0.0f, z1 };
    mesh->nverts += 2 * sides + 2;

    for (int i = 0; i < sides; i++) {
        const int j = (i + 1) % sides;

        const int b0 = base + i;
        const int b1 = base + j;
        const int t0 = base + sides + i;
        const int t1 = base + sides + j;

        /* Side quad as two triangles. */
        add_tri(mesh, b0, b1, t1, style);
        add_tri(mesh, b0, t1, t0, style);

        /* Bottom and top caps (triangle fans). */
        add_tri(mesh, bottom_center, b1, b0, style);
        add_tri(mesh, top_center, t0, t1, style);
    }
}

void r3d_build_tank(r3d_mesh_t *mesh, int sides)
{
    /* Five stacked cylinders: grey lid, black band, wide grey rim,
     * wide black band, tall black body.  Heights are 1:1:1:1:5 and the
     * stack is built along Z (the camera's up axis). */
    static const struct {
        float radius;
        float z0;
        float z1;
        uint8_t style;
    } layers[] = {
        { 0.50f,  0.78f,  1.00f, R3D_STYLE_GREY  },
        { 0.50f,  0.56f,  0.78f, R3D_STYLE_BLACK },
        { 0.60f,  0.34f,  0.56f, R3D_STYLE_GREY  },
        { 0.60f,  0.12f,  0.34f, R3D_STYLE_BLACK },
        { 0.50f, -1.00f,  0.12f, R3D_STYLE_BLACK },
    };

    r3d_mesh_clear(mesh);
    const int n = (int)(sizeof(layers) / sizeof(layers[0]));
    for (int i = 0; i < n; i++) {
        r3d_mesh_add_cylinder(mesh, sides, layers[i].radius,
                              layers[i].z0, layers[i].z1,
                              layers[i].style);
    }
}

void r3d_draw_mesh(r3d_canvas_t *canvas, const r3d_mesh_t *mesh,
                   float rot_x_deg)
{
    if (mesh == NULL || mesh->nverts <= 0 || mesh->nverts > R3D_MAX_VERTS) {
        return;
    }

    const float rot = rot_x_deg * PZ_PI / 180.0f;
    const float cr = cosf(rot);
    const float sr = sinf(rot);

    for (int i = 0; i < mesh->nverts; i++) {
        const r3d_vertex_t *v = &mesh->verts[i];

        /* Rotate the whole tank around X, then project with the fixed
         * camera. */
        const float y = v->y * cr - v->z * sr;
        const float z = v->y * sr + v->z * cr;

        PzCamera_ProjectPointFloat(v->x, y, z,
                                   &s_proj_x[i], &s_proj_y[i], &s_proj_iz[i]);
    }

    for (int i = 0; i < mesh->ntris; i++) {
        const r3d_tri_t *t = &mesh->tris[i];
        if (t->a >= mesh->nverts || t->b >= mesh->nverts ||
            t->c >= mesh->nverts) {
            continue;
        }
        if (s_proj_iz[t->a] <= 0.0f || s_proj_iz[t->b] <= 0.0f ||
            s_proj_iz[t->c] <= 0.0f) {
            continue;
        }

        const float vx[3] = {
            s_proj_x[t->a], s_proj_x[t->b], s_proj_x[t->c]
        };
        const float vy[3] = {
            s_proj_y[t->a], s_proj_y[t->b], s_proj_y[t->c]
        };
        const float iz[3] = {
            s_proj_iz[t->a], s_proj_iz[t->b], s_proj_iz[t->c]
        };

        raster_triangle(canvas, vx, vy, iz, t->style);
    }
}
