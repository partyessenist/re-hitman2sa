#ifndef REH2_VERTEXFRAMES_H
#define REH2_VERTEXFRAMES_H

#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/system/sysinterface.h"

// Inferred from ZVertAnim and ZWindControl. The wind path ignores failure.
static inline bool ReadVertexFrames(const ZBaseGeom* geom,
    unsigned int& first, unsigned int& step, unsigned int& count)
{
    return g_pSysInterface->m_renderer->m_frame->GetPrimVertAnim(
        geom->Prim(), &first, &step, &count);
}

// Keep the event member as a reference until the virtual call.
static inline void SetVertexFrame(const ZBaseGeom* geom, const float& frame)
{
    g_pSysInterface->m_renderer->m_frame->SetPrimFrameNr(geom, frame);
}

#endif
