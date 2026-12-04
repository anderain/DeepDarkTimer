/*
 * Perspective / orthographic projection, extracted from Plotter-Z's
 * camera core (common/utils.c).  MIT License, Kuki Himekawa.
 */

#include <math.h>
#include <string.h>

#include "projection.h"

#define ZOOM_LEVEL_DEFAULT  4
#define FOV_LEVEL_DEFAULT   6
#define DEFAULT_VIEW_ALPHA  330
#define DEFAULT_VIEW_BETA   30

PzCamera Camera;

static const PzCamera DefaultCamera = {
    .iViewportX = 0,
    .iViewportY = 0,
    .iViewportS = 0,
    .iAlphaDeg  = DEFAULT_VIEW_ALPHA,
    .iBetaDeg   = DEFAULT_VIEW_BETA,
    .iZoomLevel = ZOOM_LEVEL_DEFAULT,
    .iFovLevel  = FOV_LEVEL_DEFAULT,
    .sFloat = { .cosA = 1.0f, .sinA = 0.0f, .cosB = 1.0f, .sinB = 0.0f },
};

const float fZoomLevels[] = {
    0.3f,
    0.4f,
    0.5f,
    0.6f,
    0.7f,
    0.8f,
    0.9f,
    1.0f,
    1.25f,
    1.5f,
    2.0f,
    4.0f,
    6.0f
};

const int iNumZoomLevel = (int)(sizeof(fZoomLevels) / sizeof(fZoomLevels[0]));

static void update_trig(void)
{
    const float a = (float)Camera.iAlphaDeg * PZ_PI / 180.0f;
    const float b = (float)Camera.iBetaDeg * PZ_PI / 180.0f;

    Camera.sFloat.sinA = sinf(a);
    Camera.sFloat.cosA = cosf(a);
    Camera.sFloat.sinB = sinf(b);
    Camera.sFloat.cosB = cosf(b);
}

void PzCamera_Initialize(void)
{
    memcpy(&Camera, &DefaultCamera, sizeof(Camera));
    update_trig();
}

void PzCamera_Reset(int iViewportX, int iViewportY)
{
    Camera.iViewportX = iViewportX;
    Camera.iViewportY = iViewportY;
    Camera.iZoomLevel = ZOOM_LEVEL_DEFAULT;
    Camera.iFovLevel  = FOV_LEVEL_DEFAULT;
    PzCamera_SetAngles(DEFAULT_VIEW_ALPHA, DEFAULT_VIEW_BETA);
}

void PzCamera_SetAngles(int iAlphaDeg, int iBetaDeg)
{
    Camera.iAlphaDeg = iAlphaDeg;
    Camera.iBetaDeg  = iBetaDeg;
    update_trig();
}

void PzCamera_OrthoProjectFloat(float x, float y, float z,
                                int *ox, int *oy)
{
    const float scale = (float)Camera.iViewportS *
                        fZoomLevels[Camera.iZoomLevel];
    const float nx = y * Camera.sFloat.sinB - x * Camera.sFloat.cosB;
    const float ny = (x * Camera.sFloat.sinB + y * Camera.sFloat.cosB) *
                         Camera.sFloat.sinA -
                     z * Camera.sFloat.cosA;

    *ox = (int)(Camera.iViewportX + scale * nx);
    *oy = (int)(Camera.iViewportY + scale * ny);
}

void PzCamera_PerspProjectFloat(float x, float y, float z,
                                int *ox, int *oy)
{
    float sx, sy, inv_z;

    PzCamera_ProjectPointFloat(x, y, z, &sx, &sy, &inv_z);
    *ox = (int)sx;
    *oy = (int)sy;
}

void PzCamera_ProjectPointFloat(float x, float y, float z,
                                float *sx, float *sy, float *inv_z)
{
    float nx, y1, ny, nz;
    float scale;

    /* Rotate around Y axis (beta). */
    nx = y * Camera.sFloat.sinB - x * Camera.sFloat.cosB;
    y1 = x * Camera.sFloat.sinB + y * Camera.sFloat.cosB;

    /* Rotate around X axis (alpha). */
    ny = y1 * Camera.sFloat.sinA - z * Camera.sFloat.cosA;
    nz = y1 * Camera.sFloat.cosA + z * Camera.sFloat.sinA;

    /* Perspective divide. */
    nz += (float)Camera.iFovLevel;
    if (nz < 0.1f) {
        nz = 0.1f;
    }

    scale = ((float)Camera.iFovLevel / nz) *
            (float)Camera.iViewportS * fZoomLevels[Camera.iZoomLevel];

    *sx = nx * scale + (float)Camera.iViewportX;
    *sy = ny * scale + (float)Camera.iViewportY;
    *inv_z = 1.0f / nz;
}
