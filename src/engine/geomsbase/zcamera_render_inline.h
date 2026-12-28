#ifndef REH2_ZCAMERA_RENDER_INLINE_H
#define REH2_ZCAMERA_RENDER_INLINE_H

#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"

static inline void AddRenderCamera(ZRender* render, ZCAMERA* const& camera)
{
    render->AddCamera(camera, (float)camera->m_priority);
}

#endif
