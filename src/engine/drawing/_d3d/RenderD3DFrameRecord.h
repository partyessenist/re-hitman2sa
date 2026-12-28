#ifndef RENDER_D3D_FRAME_RECORD_H
#define RENDER_D3D_FRAME_RECORD_H

#include "engine/drawing/prims.h"

class ZPrimControlBase;
struct ZRenderD3DMeshVertex;
struct ZRenderD3DSkinnedVertex;

#pragma pack(push, 1)
// Mesh LOD lists and palette ranges can start two bytes off a word boundary.
struct ZRenderD3DPackedWord
{
    unsigned int value;
};

// The D3D record extends the common 0x40-byte strip layout.
struct ZRenderD3DMeshRecord : SPrimStrips
{
    // Provisional. Matches every line vertex color in the scene packs.
    unsigned int m_color;
    unsigned int m_indices;
    unsigned int m_indexCount;
    unsigned int m_alphaRef;
    unsigned int m_firstFrame, m_frameStep, m_frameCount;
    float m_modelScale;
    float m_radialOffset;
    // Provisional. Nonzero exactly for environment-mapped packed strips.
    unsigned int m_environmentMode;
    unsigned int m_environmentTexture;
    float m_environmentOpacity;
    unsigned int m_bumpTexture;
    float m_bumpMatrixScale, m_bumpLuminanceScale, m_bumpLuminanceOffset;
    unsigned int m_triangleAdjustment;

    // Virtual resolution also handles records outside the packed buffer.
    ZRenderD3DMeshVertex* Vertices(const ZPrimControlBase* frame) const;
    unsigned short* Indices(const ZPrimControlBase* frame) const;

    ZRenderD3DMeshVertex* Vertices(unsigned char* base) const;
    unsigned short* Indices(unsigned char* base) const;
    const unsigned short* Indices(const unsigned char* base) const;
};

// Type 1 and type 4 have different tails at +0x84. The six fields
// following the bone count are handles into the primitive buffer.
struct ZRenderD3DSkinnedMesh : ZRenderD3DMeshRecord
{
    unsigned int m_boneCount;
    unsigned int m_localBones;
    unsigned int m_localBoneQuats;
    unsigned int m_globalBones;
    unsigned int m_convBones;
    unsigned int m_boneDefinitions;
    unsigned int m_boneIdToIndex;
    // Each range has two words, a float count and a source offset in floats.
    unsigned int m_paletteRangeCount;
    unsigned int m_paletteRanges;

    const ZRenderD3DSkinnedVertex* SkinnedVertices(const unsigned char* base) const;
};

struct ZRenderD3DSplineRecord : ZRenderD3DMeshRecord
{
    unsigned int m_splineVertices;
    unsigned int m_splineIndices;
};
#pragma pack(pop)

#endif
