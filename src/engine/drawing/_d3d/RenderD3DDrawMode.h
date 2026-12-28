#ifndef RENDER_D3D_DRAW_MODE_H
#define RENDER_D3D_DRAW_MODE_H

// Windows DrawIndexedMesh selects these before converting to D3DPRIMITIVETYPE.
namespace MeshPrimitive
{
    enum { TriangleStrip = 0, TriangleFan = 1, LineStrip = 2 };
}

// The Windows renderer combines the global and camera disable masks
// separately from each primitive's draw mode.
namespace RenderFeature
{
    enum { Textures = 1, Lighting = 2 };
}

#include "engine/drawing/drawmode.h"

#endif
