#ifndef REH2_WINDOW_PROJECTION_INLINE_H
#define REH2_WINDOW_PROJECTION_INLINE_H

#include "engine/geomsbase/zcamera.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zwindows/interface.h"

static inline void WindowViewportPosition(ZCAMERA* camera, float (&pos)[3], float (&viewport)[4])
{
    camera->GetViewport(viewport);
    pos[0] -= (g_pSysInterface->m_displayWidth >> 1) * viewport[2];
    pos[1] -= (g_pSysInterface->m_displayHeight >> 1) * viewport[3];
    pos[2] += 6.0f;
}

static inline void WindowViewportScale(ZCAMERA* camera, const float (&pos)[3],
    const float (&viewport)[4], const float (&objectScale)[2], float (&scale)[3])
{
    float aspect = (g_pSysInterface->m_displayWidth * viewport[2])
        / (g_pSysInterface->m_displayHeight * viewport[3]);
    float zoom = camera->m_scale / pos[2];
    scale[0] = objectScale[0] / (g_pSysInterface->m_displayWidth * zoom * viewport[2]);
    scale[1] = -objectScale[1] / (g_pSysInterface->m_displayHeight * zoom * aspect * viewport[3]);
    scale[2] = 1.0f;
}

// The callers report different positions after a successful test.
inline bool SMouseColi::CloserHit(const float* low, const float* high, float depth) const
{
    return low[0] < 0 && high[0] > 0 && low[1] < 0 && high[1] > 0 && depth < position[2];
}

inline void SMouseColi::SetTarget(ZGEOM* target)
{
    ref = g_pSysInterface->m_engine->GeomPtrToRef(target);
}

#endif
