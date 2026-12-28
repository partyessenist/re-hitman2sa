#include "engine/system/module_delete.h"
#include "zprimcontrolwintel.h"
#include "engine/drawing/_d3d/RenderD3DFrameRecord.h"
#include "engine/drawing/_d3d/RenderD3DMeshVertex.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/_wintel/ztexturewintel.h"
#include "engine/drawing/texturepack.h"
#include "engine/drawing/prims.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/drawing/renderbase.h"
#include "engine/system/module_debug.h"
#include <string.h>
#include <stddef.h>

#include "engine/drawing/_d3d/RenderD3DFrameRecord.inl"

ZPrimControlWintel::ZPrimControlWintel(bool value)
    : ZPrimControlBase(value)
{
}

ZPrimControlWintel::~ZPrimControlWintel()
{
}

unsigned int ZPrimControlWintel::GetPrimSize(const SPrims* prim) const
{
    switch (prim->lType)
    {
    case SPrimHeader::Strip: return sizeof(ZRenderD3DMeshRecord);
    case SPrimHeader::Bones: return sizeof(ZRenderD3DSkinnedMesh);
    case SPrimHeader::Spline: return sizeof(ZRenderD3DSplineRecord);
    case SPrimHeader::Light:
        switch (static_cast<const SPrimLight*>(prim)->lLightType)
        {
        case SPrimLight::Omni: return sizeof(SPrimLightOmni);
        case SPrimLight::Spot: return sizeof(SPrimLightSpot);
        case SPrimLight::Directional: return sizeof(SPrimLightDirectional);
        case SPrimLight::SpotSquare: return sizeof(SPrimLightSpotSquare);
        }
        ModuleDebugBreak();
    }
    ModuleDebugBreak();
}

unsigned int ZPrimControlWintel::GetNumEntries(unsigned int handle, unsigned int kind)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    if (record->lType == SPrimHeader::Strip)
    {
        switch (kind)
        {
        case IndexData: return record->m_indexCount;
        case PositionData:
        case ColorData:
        case NormalData:
        case UVData: return record->lNrEntries * record->m_frameCount;
        }
        ModuleDebugBreak();
    }
    ModuleDebugBreak();
}

unsigned int ZPrimControlWintel::CopySinglePrim(unsigned int handle, unsigned int flags)
{
    const SPrims* source = static_cast<const SPrims*>(GetPrimData(handle));
    unsigned int copy = AddPrimDataUnique(source, GetPrimSize(source));
    if (flags & VertexData)
    {
        ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(copy));
        if (record->lType != SPrimHeader::Strip)
            ModuleDebugBreak();
        record->lVertices = AddPrimDataUnique(GetPrimData(record->lVertices),
            record->lNrEntries * record->m_frameCount * sizeof(ZRenderD3DMeshVertex));
    }
    return copy;
}

static inline void CheckMeshCapacity(unsigned int capacity, unsigned int count)
{
    if (capacity < count)
        ModuleDebugBreak();
}

void ZPrimControlWintel::ReadMeshAttribute(unsigned int handle, unsigned int kind, void* output, unsigned int count)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    if (record->lType != SPrimHeader::Strip)
        return;
    if (kind == IndexData)
    {
        CheckMeshCapacity(record->m_indexCount, count);
        const unsigned short* indices = record->Indices(this);
        unsigned short* result = static_cast<unsigned short*>(output);
        for (unsigned int i = 0; i < count; ++i)
            result[i] = indices[i];
        return;
    }
    const ZRenderD3DMeshVertex* vertices = record->Vertices(this);
    CheckMeshCapacity(record->lNrEntries * record->m_frameCount, count);
    if (kind == PositionData)
    {
        float* values = static_cast<float*>(output);
        for (unsigned int i = 0; i < count; ++i)
        {
            vcpy(values, vertices[i].position);
            values += 3;
        }
    }
    else if (kind == ColorData)
    {
        unsigned int* values = static_cast<unsigned int*>(output);
        for (unsigned int i = 0; i < count; ++i)
        {
            values[0] = vertices[i].color;
            ++values;
        }
    }
    else if (kind == NormalData)
    {
        float* values = static_cast<float*>(output);
        for (unsigned int i = 0; i < count; ++i)
        {
            vcpy(values, vertices[i].normal);
            values += 3;
        }
    }
    else
    {
        float* values = static_cast<float*>(output);
        for (unsigned int i = 0; i < count; ++i)
        {
            // Each read includes the next vertex's first word. The output advances by two.
            const unsigned char* uv = reinterpret_cast<const unsigned char*>(vertices)
                + i * sizeof(*vertices) + offsetof(ZRenderD3DMeshVertex, uv);
            memcpy(values, uv, sizeof(float));
            memcpy(values + 1, uv + sizeof(float), sizeof(float));
            memcpy(values + 2, uv + 2 * sizeof(float), sizeof(float));
            values += 2;
        }
    }
}

void ZPrimControlWintel::SetPrimExtraData(unsigned int handle, unsigned int kind, const void* input, unsigned int count)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    if (record->lType != SPrimHeader::Strip)
        return;
    ZRenderD3DMeshVertex* vertices = record->Vertices(this);
    CheckMeshCapacity(record->lNrEntries * record->m_frameCount, count);
    if (kind == PositionData)
    {
        const float* values = static_cast<const float*>(input);
        for (unsigned int i = 0; i < count; ++i)
        {
            vcpy(vertices[i].position, values);
            values += 3;
        }
    }
    else if (kind == ColorData)
    {
        const unsigned int* values = static_cast<const unsigned int*>(input);
        for (unsigned int i = 0; i < count; ++i)
        {
            vertices[i].color = values[0];
            ++values;
        }
    }
    else if (kind == NormalData)
    {
        const float* values = static_cast<const float*>(input);
        for (unsigned int i = 0; i < count; ++i)
        {
            vcpy(vertices[i].normal, values);
            values += 3;
        }
    }
    else
    {
        const float* values = static_cast<const float*>(input);
        for (unsigned int i = 0; i < count; ++i)
        {
            vertices[i].uv[0] = values[0];
            vertices[i].uv[1] = values[1];
            values += 2;
        }
    }
}

void ZPrimControlWintel::GetVerticesColor(unsigned int handle, unsigned int* output, unsigned int count) const
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    ZRenderD3DMeshVertex* vertices = record->Vertices(this);
    while (count--)
    {
        ColorIUTOU(output, &vertices->color);
        ++vertices;
        ++output;
    }
}

void ZPrimControlWintel::CopyPrimDrawMode(unsigned int destination, unsigned int source)
{
    SPrimStrips* to = static_cast<SPrimStrips*>(GetPrimData(destination));
    SPrimStrips* from = static_cast<SPrimStrips*>(GetPrimData(source));
    to->lDrawMode = from->lDrawMode;
    to->lTextureId = from->lTextureId;
}

void ZPrimControlWintel::SetActiveNrTriangles(unsigned int handle, unsigned int count)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    unsigned short* indices = record->Indices(this);
    *indices = static_cast<unsigned short>(count);
    record->lNrEntries = static_cast<unsigned short>(count * 3);
}

unsigned int ZPrimControlWintel::GetActiveNrTriangles(unsigned int handle)
{
    return static_cast<SPrimStrips*>(GetPrimData(handle))->lNrEntries / 3;
}

unsigned int ZPrimControlWintel::GetVerticesXYZ(unsigned int handle, float* output, unsigned int count)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    ZRenderD3DMeshVertex* vertices = record->Vertices(this);
    const unsigned short* indices = record->Indices(this);
    ++indices;
    unsigned int available = *indices++;
    if (count > available)
        count = available;
    unsigned int remaining = count;
    while (remaining--)
    {
        vcpy(output, vertices[*indices].position);
        output += 3;
        ++indices;
    }
    return count;
}

const float* ZPrimControlWintel::GetLocalPrimBonesQuats(unsigned int handle)
{
    ZRenderD3DSkinnedMesh* record = static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle));
    return static_cast<const float*>(GetPrimData(record->m_localBoneQuats));
}

const ZBone* ZPrimControlWintel::GetLocalPrimBones(unsigned int handle)
{
    ZRenderD3DSkinnedMesh* record = static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle));
    return static_cast<const ZBone*>(GetPrimData(record->m_localBones));
}

const ZBone* ZPrimControlWintel::GetGlobalPrimBones(unsigned int handle)
{
    ZRenderD3DSkinnedMesh* record = static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle));
    return static_cast<const ZBone*>(GetPrimData(record->m_globalBones));
}

const float* ZPrimControlWintel::GetConvBones(unsigned int handle) const
{
    ZRenderD3DSkinnedMesh* record = static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle));
    return static_cast<const float*>(GetPrimData(record->m_convBones));
}

const SBoneDefinition* ZPrimControlWintel::GetBoneDefinitions(unsigned int handle)
{
    ZRenderD3DSkinnedMesh* record = static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle));
    return static_cast<const SBoneDefinition*>(GetPrimData(record->m_boneDefinitions));
}

const unsigned char* ZPrimControlWintel::GetBoneIdToIndexLookup(unsigned int handle)
{
    ZRenderD3DSkinnedMesh* record = static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle));
    return static_cast<const unsigned char*>(GetPrimData(record->m_boneIdToIndex));
}

int ZPrimControlWintel::GetNrBones(unsigned int handle)
{
    return static_cast<ZRenderD3DSkinnedMesh*>(GetPrimData(handle))->m_boneCount;
}

bool ZPrimControlWintel::GetPrimVertAnim(unsigned int handle, unsigned int* first, unsigned int* step, unsigned int* count)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    if (record->lType != SPrimHeader::Strip)
        return false;
    *first = record->m_firstFrame;
    *step = record->m_frameStep;
    *count = record->m_frameCount;
    return true;
}

static __forceinline void ReadTextureCount(ZTextureWintel* texture, unsigned int& count)
{
    if (texture && texture->frames)
        count = TextureFrames::Count(texture->frames);
}

bool ZPrimControlWintel::GetPrimTextureAnimData(unsigned int handle, unsigned int* count) const
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    if (record->lType != SPrimHeader::Strip)
        return false;
    unsigned int first = 0;
    unsigned int second = 0;
    unsigned int third = 0;
    ReadTextureCount(g_pSysInterface->m_renderer->GetTextureManager()->GetRecord(record->lTextureId, 0), first);
    ReadTextureCount(g_pSysInterface->m_renderer->GetTextureManager()->GetRecord(record->m_environmentTexture, 0), second);
    ReadTextureCount(g_pSysInterface->m_renderer->GetTextureManager()->GetRecord(record->m_bumpTexture, 0), third);
    unsigned int maximum = max(first, max(second, third));
    *count = maximum;
    return maximum != 0;
}

static inline ZDrawEntry* GetCacheSlot(const ZBaseGeom* descriptor)
{
    return g_pSysInterface->m_currentRender->m_cache->GetDrawEntry(descriptor);
}

void ZPrimControlWintel::SetPrimTextureFrameNr(const ZBaseGeom* descriptor, float value)
{
    if (descriptor->DrawId())
        GetCacheSlot(descriptor)->textureFrameNr = value;
}

float* ZPrimControlWintel::GetPrimSplineVertices(unsigned int handle)
{
    ZRenderD3DSplineRecord* record = static_cast<ZRenderD3DSplineRecord*>(GetPrimData(handle));
    return static_cast<float*>(GetPrimData(record->m_splineVertices));
}

int* ZPrimControlWintel::GetPrimSplineIndices(unsigned int handle)
{
    ZRenderD3DSplineRecord* record = static_cast<ZRenderD3DSplineRecord*>(GetPrimData(handle));
    return static_cast<int*>(GetPrimData(record->m_splineIndices));
}

void ZPrimControlWintel::ProcessMeshes(ZRenderD3DTriangleSink* sink, unsigned int head, unsigned int flags)
{
    REH2_FOR_EACH_PRIM(this, SPrimStrips, record, head)
    {
        if (record->lColiBits & flags)
            ProcessMesh(sink, record);
    }
}

class ZRenderD3DTriangleSink
{
public:
    virtual void Reserved00() = 0;
    virtual V3* AllocateTriangle(unsigned int kind) = 0;
};

struct ZRenderD3DStripVertex
{
    float position[3];
    float unknown;
};

static __forceinline void EmitStrip(ZRenderD3DTriangleSink* sink, const ZRenderD3DStripVertex* strip, unsigned int count)
{
    if (count > 2)
    {
        for (unsigned int i = 0; i != count - 2; ++strip, ++i)
        {
            V3* triangle = sink->AllocateTriangle(0);
            vcpy(triangle[0], strip[0].position);
            if (i & 1)
            {
                vcpy(triangle[2], strip[1].position);
                vcpy(triangle[1], strip[2].position);
            }
            else
            {
                vcpy(triangle[1], strip[1].position);
                vcpy(triangle[2], strip[2].position);
            }
        }
    }
}

void ZPrimControlWintel::ProcessMesh(ZRenderD3DTriangleSink* sink, SPrimStrips* source)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(source);
    if (record->lType != SPrimHeader::Strip)
        return;
    const unsigned short* indices = record->Indices(this);
    unsigned int groups = *indices++;
    const ZRenderD3DMeshVertex* vertices = record->Vertices(this);
    ZRenderD3DStripVertex strip[5000];
    for (unsigned int group = 0; group < groups; ++group)
    {
        unsigned int elements = *indices++;
        vcpy(strip[0].position, vertices[*indices++].position);
        unsigned int count = 1;
        for (unsigned int i = 1; i < elements; ++i)
        {
            vcpy(strip[count++].position, vertices[*indices++].position);
            if (indices[0] == indices[-1])
            {
                EmitStrip(sink, strip, count);
                count = 0;
            }
        }
        EmitStrip(sink, strip, count);
    }
}

void ZPrimControlWintel::SetSubPrimOnTop(unsigned int head, unsigned int target)
{
    float minScale = 1.0f;
    float maxOffset = 0.0f;
    REH2_FOR_EACH_PRIM(this, const ZRenderD3DMeshRecord, mesh, head)
    {
        if (mesh->lType == SPrimHeader::Strip)
        {
            if (minScale > mesh->m_modelScale)
                minScale = mesh->m_modelScale;
            if (maxOffset < mesh->m_radialOffset)
                maxOffset = mesh->m_radialOffset;
        }
    }
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(target));
    if (record->lType == SPrimHeader::Strip)
    {
        float scaled = (1.0f - minScale) * 255.0f;
        int level = static_cast<int>(scaled * 25.0f + 0.5f) + 1;
        if (level >= 64)
            level = 64;
        record->m_modelScale = 1.0f - level * (1.0f / (255.0f * 25.0f));
        record->m_radialOffset = maxOffset;
    }
}

bool ZPrimControlWintel::HasKeys(unsigned int handle)
{
    ZRenderD3DMeshRecord* record = static_cast<ZRenderD3DMeshRecord*>(GetPrimData(handle));
    if (record->lType == SPrimHeader::Strip)
        return record->m_frameCount != 1;
    return false;
}
