#ifndef RENDER_D3D_SKINNING_H
#define RENDER_D3D_SKINNING_H

#include "RenderD3DFrameRecord.h"

#pragma pack(push, 1)
struct ZRenderD3DSkinnedVertex
{
    enum { MaxInfluences = 4, StoredWeights = MaxInfluences - 1 };

    struct Weights
    {
        float value[StoredWeights];

        inline float At(unsigned int v, unsigned int j) const;
    };

    V3 position;
    Weights weight;
    unsigned char index[MaxInfluences];
    V3 normal;
    unsigned int color;
    V2 uv;

    static inline const float* BlendTransform(const ZRenderD3DSkinnedVertex* vertices,
        unsigned int v, unsigned int j, const float* palette);

    // VC6 uses the original vertex base for the implicit fourth weight.
    static inline float BlendWeight(const ZRenderD3DSkinnedVertex* vertices, const Weights* weights,
        unsigned int v, unsigned int j)
    {
        return j != StoredWeights ? weights->At(v, j)
            : 1.0f - (vertices[v].weight.value[0] +
                vertices[v].weight.value[2] + vertices[v].weight.value[1]);
    }
};
#pragma pack(pop)

#endif
