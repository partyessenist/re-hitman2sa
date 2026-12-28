#ifndef RENDER_D3D_FRAME_ANIMATION_H
#define RENDER_D3D_FRAME_ANIMATION_H

#include "RenderD3DFrameRecord.h"
#include "RenderD3DMeshVertex.h"

namespace MeshAnimation
{

// Zero selects the start of the clip. Only the second index is capped.
static inline float SelectFrames(const ZRenderD3DMeshRecord& record, const float& frameNr,
    int& frame, unsigned int& next)
{
    float time = 0.0f;
    if (frameNr != 0.0f)
        time = (frameNr - record.m_firstFrame) / record.m_frameStep;
    frame = static_cast<int>(time);
    float fraction = time - frame;
    next = frame + 1;
    if (next > record.m_frameCount - 1)
        next = record.m_frameCount - 1;
    return fraction;
}

static inline unsigned int HalfColor(unsigned int packed)
{
    return (packed >> 1) & 0x7f7f7f7f;
}

#define REH2_COPY_MESH_VERTEX(dest, src, packed) \
    do { \
        vcpy((dest).position, (src).position); \
        (dest).normal[0] = (src).normal[0]; \
        (dest).normal[1] = (src).normal[1]; \
        (dest).normal[2] = (src).normal[2]; \
        (dest).color = (packed); \
        (dest).uv[0] = (src).uv[0]; \
        (dest).uv[1] = (src).uv[1]; \
    } while (0)

// A direct draw supplies one pair. Batched lighting passes the spans and index.
static inline void Interpolate(ZRenderD3DMeshVertex& dest, const ZRenderD3DMeshVertex* a,
    const ZRenderD3DMeshVertex* b, float fraction, bool halveColor, unsigned int j = 0)
{
    dest.position[0] = a[j].position[0] + (b[j].position[0] - a[j].position[0]) * fraction;
    dest.position[1] = a[j].position[1] + (b[j].position[1] - a[j].position[1]) * fraction;
    dest.position[2] = a[j].position[2] + (b[j].position[2] - a[j].position[2]) * fraction;
    dest.normal[0] = a[j].normal[0] + (b[j].normal[0] - a[j].normal[0]) * fraction;
    dest.normal[1] = a[j].normal[1] + (b[j].normal[1] - a[j].normal[1]) * fraction;
    dest.normal[2] = a[j].normal[2] + (b[j].normal[2] - a[j].normal[2]) * fraction;
    dest.color = halveColor ? HalfColor(a[j].color) : a[j].color;
    dest.uv[0] = a[j].uv[0] + (b[j].uv[0] - a[j].uv[0]) * fraction;
    dest.uv[1] = a[j].uv[1] + (b[j].uv[1] - a[j].uv[1]) * fraction;
}

}

#endif
