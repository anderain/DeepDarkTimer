#pragma once

/*
 * Perspective / orthographic projection, extracted from Plotter-Z's
 * camera core (common/utils.c).  MIT License, Kuki Himekawa.
 *
 * The camera rotates the scene around two axes (beta then alpha), then
 * applies a simple perspective divide.  Coordinates are normalised
 * around the origin, with the viewport centre in logical pixels.
 */

#define PZ_PI 3.14159265f

typedef struct {
    int iViewportX;
    int iViewportY;
    int iViewportS;     /* base scale in pixels                 */
    int iAlphaDeg;
    int iBetaDeg;
    int iZoomLevel;
    int iFovLevel;      /* only used by the perspective divide  */
    struct {
        float cosA;
        float sinA;
        float cosB;
        float sinB;
    } sFloat;
} PzCamera;

extern PzCamera       Camera;
extern const float    fZoomLevels[];
extern const int      iNumZoomLevel;

void PzCamera_Initialize(void);
void PzCamera_Reset(int iViewportX, int iViewportY);
void PzCamera_SetAngles(int iAlphaDeg, int iBetaDeg);

void PzCamera_OrthoProjectFloat(float x, float y, float z, int *ox, int *oy);
void PzCamera_PerspProjectFloat(float x, float y, float z, int *ox, int *oy);

/* Float-output perspective projection for triangle rasterisation.
 * (sx, sy) are viewport-relative screen coordinates; inv_z = 1 / nz
 * (larger means nearer).  Returns a clamped, positive inverse depth. */
void PzCamera_ProjectPointFloat(float x, float y, float z,
                                float *sx, float *sy, float *inv_z);
