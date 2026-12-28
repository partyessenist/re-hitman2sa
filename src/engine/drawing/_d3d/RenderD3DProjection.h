#ifndef REH2_RENDER_D3D_PROJECTION_H
#define REH2_RENDER_D3D_PROJECTION_H

#include <d3d8.h>

struct ZRenderD3DProjection : D3DMATRIX
{
    void Perspective(float left, float right, float bottom, float top, float nearZ, float farZ);
    void Orthographic(float left, float right, float bottom, float top, float nearZ, float farZ);
};

#endif
