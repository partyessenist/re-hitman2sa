#ifndef REH2_RENDER_D3D_SCENE_PROJECTION_H
#define REH2_RENDER_D3D_SCENE_PROJECTION_H

#include "engine/drawing/renderwin.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/trigonometry.h"

// The two callers apply the aspect factors in a different order on x87.
static inline void SetPerspective(ZRenderD3DWindowState* state, const ZCAMERA* camera, float farZ,
    float aspectNumerator, float scale, float aspectFactor)
{
    float nearZ = camera->m_nearDistance;
    if (nearZ < 5.0f)
        nearZ = 5.0f;
    float height = RenderTan(camera->m_fieldOfView * 0.5f) * nearZ;
    float width = height;
    height = (aspectNumerator / scale) * height * aspectFactor;
    state->SetProjection(-width, width, -height, height, nearZ, farZ, false);
}

#endif
