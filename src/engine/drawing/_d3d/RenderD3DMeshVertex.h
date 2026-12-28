#ifndef RENDER_D3D_MESH_VERTEX_H
#define RENDER_D3D_MESH_VERTEX_H

#include "engine/zstdlib/zmath_types.h"
#include <d3d8.h>

#pragma pack(push, 1)
struct ZRenderD3DMeshVertex
{
    enum { FVF = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1 };

    V3 position;
    V3 normal;
    unsigned int color;
    V2 uv;
};
#pragma pack(pop)

#endif
