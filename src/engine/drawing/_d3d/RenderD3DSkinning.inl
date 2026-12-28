#ifndef RENDER_D3D_SKINNING_INL
#define RENDER_D3D_SKINNING_INL

#include "RenderD3DFrameAnimation.h"
#include "RenderD3DSkinning.h"
#include <string.h>

// The two loops keep their own matrix and offset workspaces. Use plain
// lvalues here. VC6 changes the address calculations in both loops with
// a force-inlined function. Each group of four floats ends in translation.
#define REH2_BUILD_BONE_TRANSFORM(out, pose, bind, offset, matrix) \
    do { \
        tmat(matrix, (pose)->m_matrix); \
        mmmul(matrix, (bind)->m_matrix); \
        vmtmul(offset, (bind)->m_position, matrix); \
        vcpy((out), (matrix) + 6); \
        vcpy((out) + 4, (matrix) + 3); \
        vcpy((out) + 8, matrix); \
        (out)[3] = (pose)->m_position[0] - (offset)[0]; \
        (out)[7] = (pose)->m_position[1] - (offset)[1]; \
        (out)[11] = (pose)->m_position[2] - (offset)[2]; \
    } while (0)

// The weight rows start at +12 in successive 52-byte vertex records.
inline float ZRenderD3DSkinnedVertex::Weights::At(unsigned int v, unsigned int j) const
{
    const unsigned char* base = reinterpret_cast<const unsigned char*>(this);
    const Weights* row = reinterpret_cast<const Weights*>(base + v * sizeof(ZRenderD3DSkinnedVertex));
    return row->value[j];
}

// Keep the vertex byte stride independent of the influence number.
// Indexing vertices[v] directly changes both CPU draw loops in VC6.
inline const float* ZRenderD3DSkinnedVertex::BlendTransform(const ZRenderD3DSkinnedVertex* vertices,
    unsigned int v, unsigned int j, const float* palette)
{
    const unsigned int& byteOffset = v * sizeof(ZRenderD3DSkinnedVertex);
    const ZRenderD3DSkinnedVertex* vertex = reinterpret_cast<const ZRenderD3DSkinnedVertex*>(
        reinterpret_cast<const unsigned char*>(vertices) + byteOffset);
    // Offsets are already in four-float shader rows.
    const unsigned int& firstRow = vertex->index[j];
    return palette + 4 * firstRow;
}

// The clipping and both CPU skinning paths pack the same ranges as the
// shader. Each c17..c94 register holds four floats. Fog begins at c95.
namespace Skinning
{
    enum { LightBase = 8, PaletteBase = 17, Fog = 95, PaletteFloats = (Fog - PaletteBase) * 4 };

    static inline const ZRenderD3DPackedWord* PaletteRanges(const unsigned char* base,
        const ZRenderD3DSkinnedMesh* mesh)
    {
        return reinterpret_cast<const ZRenderD3DPackedWord*>(base + mesh->m_paletteRanges);
    }

    // Each pair gives a float count and a source offset in floats.
    static inline void ReadPaletteRange(const ZRenderD3DPackedWord*& words,
        unsigned int& length, unsigned int& start)
    {
        length = words++->value;
        start = words++->value;
    }

    // Keep the pBoneDest load after the nonempty range test.
    static __forceinline void PackPalette(float* palette, const unsigned char* base,
        const ZRenderD3DSkinnedMesh* mesh, const float* const& transforms)
    {
        const ZRenderD3DPackedWord* range = Skinning::PaletteRanges(base, mesh);
        unsigned int used = 0;
        unsigned int blocks = mesh->m_paletteRangeCount;
        for (unsigned int block = 0; block < blocks; ++block)
        {
            unsigned int length, start;
            Skinning::ReadPaletteRange(range, length, start);
            memcpy(palette + used, transforms + start, length * sizeof(float));
            used += length;
        }
    }

    static __forceinline void AccumulateInfluence(float* point, float* normal,
        const ZRenderD3DSkinnedVertex* vertices, unsigned int v, const float* m, float weight)
    {
        float x = vertices[v].position[0], y = vertices[v].position[1], z = vertices[v].position[2];
        point[0] += (x * m[0] + y * m[1] + z * m[2] + m[3]) * weight;
        point[1] += (x * m[4] + y * m[5] + z * m[6] + m[7]) * weight;
        point[2] += (x * m[8] + y * m[9] + z * m[10] + m[11]) * weight;
        x = vertices[v].normal[0]; y = vertices[v].normal[1]; z = vertices[v].normal[2];
        normal[0] += (x * m[0] + y * m[1] + z * m[2]) * weight;
        normal[1] += (x * m[4] + y * m[5] + z * m[6]) * weight;
        normal[2] += (x * m[8] + y * m[9] + z * m[10]) * weight;
    }

    static __forceinline void WriteVertex(ZRenderD3DMeshVertex* dest, const ZRenderD3DSkinnedVertex* vertices,
        unsigned int v, const float* point, const float* normal, bool halveColor)
    {
        dest[v].position[0] = point[0];
        dest[v].position[1] = point[1];
        dest[v].position[2] = point[2];
        dest[v].normal[0] = normal[0];
        dest[v].normal[1] = normal[1];
        dest[v].normal[2] = normal[2];
        dest[v].color = halveColor ? MeshAnimation::HalfColor(vertices[v].color) : vertices[v].color;
        dest[v].uv[0] = vertices[v].uv[0];
        dest[v].uv[1] = vertices[v].uv[1];
    }

    static __forceinline void SkinVertices(ZRenderD3DMeshVertex* dest, const ZRenderD3DSkinnedVertex* vertices,
        const float* palette, unsigned int vertexCount, bool halveColor)
    {
        const ZRenderD3DSkinnedVertex::Weights* weights = &vertices->weight;
        for (unsigned int v = 0; v < vertexCount; ++v)
        {
            float point[4] = { 0, 0, 0, 0 };
            float normal[4];
            normal[2] = normal[1] = normal[0] = 0;
            for (unsigned int j = 0; j < ZRenderD3DSkinnedVertex::MaxInfluences; ++j)
            {
                float weight = ZRenderD3DSkinnedVertex::BlendWeight(vertices, weights, v, j);
                if (weight == 0.0f)
                    break;
                const float* m = ZRenderD3DSkinnedVertex::BlendTransform(vertices, v, j, palette);
                AccumulateInfluence(point, normal, vertices, v, m, weight);
            }
            WriteVertex(dest, vertices, v, point, normal, halveColor);
        }
    }
}

#endif
