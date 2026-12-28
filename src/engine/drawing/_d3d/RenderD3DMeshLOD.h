#ifndef REH2_RENDER_D3D_MESH_LOD_H
#define REH2_RENDER_D3D_MESH_LOD_H

#include "RenderD3DFrameRecord.h"

namespace MeshLOD
{
    static inline unsigned int Mask(unsigned char level)
    {
        return 1u << level;
    }

    // Each offset leads to a count followed by that level's mesh handles.
#pragma pack(push, 1)
    struct LevelTable
    {
        unsigned int offsets[8];
    };
#pragma pack(pop)

    static inline const ZRenderD3DPackedWord* MeshList(const unsigned char* base,
        const SPrimStrips* head, unsigned int level)
    {
        const LevelTable* table = reinterpret_cast<const LevelTable*>(base + head->lLODArray);
        return reinterpret_cast<const ZRenderD3DPackedWord*>(base + table->offsets[level]);
    }
}

#endif
