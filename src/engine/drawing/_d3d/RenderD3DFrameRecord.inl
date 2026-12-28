#include "RenderD3DFrameRecord.h"
#include "engine/drawing/zprimcontrolbase.h"

inline ZRenderD3DMeshVertex* ZRenderD3DMeshRecord::Vertices(const ZPrimControlBase* frame) const
{
    return static_cast<ZRenderD3DMeshVertex*>(frame->GetPrimData(lVertices));
}

inline unsigned short* ZRenderD3DMeshRecord::Indices(const ZPrimControlBase* frame) const
{
    return static_cast<unsigned short*>(frame->GetPrimData(m_indices));
}

inline ZRenderD3DMeshVertex* ZRenderD3DMeshRecord::Vertices(unsigned char* base) const
{
    return reinterpret_cast<ZRenderD3DMeshVertex*>(base + lVertices);
}

inline unsigned short* ZRenderD3DMeshRecord::Indices(unsigned char* base) const
{
    return reinterpret_cast<unsigned short*>(base + m_indices);
}

inline const unsigned short* ZRenderD3DMeshRecord::Indices(const unsigned char* base) const
{
    return reinterpret_cast<const unsigned short*>(base + m_indices);
}

inline const ZRenderD3DSkinnedVertex* ZRenderD3DSkinnedMesh::SkinnedVertices(const unsigned char* base) const
{
    return reinterpret_cast<const ZRenderD3DSkinnedVertex*>(base + lVertices);
}
