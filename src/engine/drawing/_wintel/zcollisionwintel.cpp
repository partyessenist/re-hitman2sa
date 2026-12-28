#include "engine/system/module_delete.h"
#include "zcollisionwintel.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/_d3d/RenderD3DFrameRecord.h"
#include "engine/drawing/_d3d/RenderD3DMeshVertex.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/collisionmath_inline.h"

#include "engine/drawing/_d3d/RenderD3DFrameRecord.inl"

ZCollisionWintel::ZCollisionWintel(bool value)
    : ZCollisionBase(value)
{
}

ZCollisionWintel::~ZCollisionWintel()
{
}

static inline ZRenderD3DMeshRecord* StripMesh(unsigned char* base, const STempStripsUniqueId* id)
{
    return reinterpret_cast<ZRenderD3DMeshRecord*>(base + id->lIdHi);
}

unsigned int ZCollisionWintel::GetColiBits(const STempStripsUniqueId* id) const
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    return StripMesh(base, id)->lColiBits;
}

// Windows addresses the primitive's index table directly. PS2 splits the same
// 15 bits into a packet number and a vertex offset within that packet.
static inline unsigned int StripStart(const STempStripsUniqueId* id)
{
    return (id->lIdLo >> 16) & 0x7fff;
}

static inline unsigned int StripLength(const STempStripsUniqueId* id)
{
    return id->lIdLo & 0xffff;
}

static inline bool StripReversed(const STempStripsUniqueId* id)
{
    return (id->lIdLo >> 31) & 1;
}

static inline unsigned int BoxOutcode(const float* v, const float* size)
{
    unsigned int flags = 0;
    if (v[0] > size[0])
        flags |= 1;
    else if (v[0] < -size[0])
        flags |= 2;
    if (v[1] > size[1])
        flags |= 4;
    else if (v[1] < -size[1])
        flags |= 8;
    if (v[2] > size[2])
        flags |= 16;
    else if (v[2] < -size[2])
        flags |= 32;
    return flags;
}

ZRawStrip* ZCollisionWintel::GetStripVerticesFromId(ZRawStrip* strip, const STempStripsUniqueId* id,
    unsigned int mask, const float* matrix, const float* center, const float* size) const
{
    bool reversed = StripReversed(id);
    unsigned int start = StripStart(id);
    unsigned int end = start + StripLength(id);
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DMeshRecord* prim = StripMesh(base, id);
    if (!(prim->lColiBits & mask))
        return strip;
    float* dest = RawStripVertices(strip);
    ZRenderD3DMeshVertex* vertices = reinterpret_cast<ZRenderD3DMeshVertex*>(base + prim->lVertices);
    if (reversed)
        --start;
    unsigned short* indices = reinterpret_cast<unsigned short*>(base + prim->m_indices) + start;
    unsigned int length = end - start;
    if (length > ZRawStrip::MaxVertices)
        ModuleDebugBreak();

    // A triangle outside the same face at all three vertices can be skipped.
    unsigned char codes[32];
    int count = length;
    int i;
    for (i = 0; i != count; ++i)
    {
        vsub(dest, vertices[*indices].position, center);
        vmtmul(dest, matrix);
        unsigned int flags = BoxOutcode(dest, size);
        dest += 3;
        ++indices;
        codes[i] = static_cast<unsigned char>(flags);
        if (i >= 2 && !(codes[i - 2] & codes[i - 1] & flags))
            break;
    }
    if (i == count)
    {
        strip->m_lTriangleStartNr = 0;
        strip->m_lLength = 0;
        return strip;
    }
    // Keep the winding of the first surviving triangle when compacting.
    if (i > 3)
    {
        float* first = RawStripVertices(strip);
        length -= i - 2;
        if (i & 1)
        {
            vcpy(first, dest - 9);
            ++length;
            first += 3;
        }
        vcpy(first, dest - 9);
        vcpy(first + 3, dest - 6);
        vcpy(first + 6, dest - 3);
        dest = first + 9;
    }
    ++i;
    strip->m_lTriangleStartNr = i - 3;
    if (!(i & 1))
        --strip->m_lTriangleStartNr;
    unsigned int skipped = 0;
    for (; i != count; ++i)
    {
        vsub(dest, vertices[*indices].position, center);
        vmtmul(dest, matrix);
        unsigned int flags = BoxOutcode(dest, size);
        dest += 3;
        ++indices;
        codes[i] = static_cast<unsigned char>(flags);
        if (codes[i - 1] & codes[i - 2] & flags)
            ++skipped;
        else
            skipped = 0;
    }
    // Only trim the final run. Gaps within the strip stay in the output.
    if (skipped)
    {
        dest -= skipped * 3;
        length -= skipped;
    }
    strip->m_HitCache = *id;
    strip->m_lLength = length;
    return reinterpret_cast<ZRawStrip*>(dest);
}

static inline bool CheckSubStripLineCollision(const ZRenderD3DMeshVertex* vertices, unsigned int start,
    unsigned int length, bool reversed, const float* position, const float* direction, bool bothSides,
    const unsigned short* table)
{
    unsigned int end = start + length;
    const unsigned short* indices = table;
    for (unsigned int i = start; i != end - 2; ++i)
    {
        float t;
        const unsigned short* nextIndices = indices + 1;
        if (reversed)
        {
            if (IntersectTriangleAndLine(position, direction, vertices[indices[0]].position,
                vertices[indices[2]].position, vertices[indices[1]].position, t, bothSides))
                return true;
        }
        else
        {
            if (IntersectTriangleAndLine(position, direction, vertices[indices[0]].position,
                vertices[indices[1]].position, vertices[indices[2]].position, t, bothSides))
                return true;
        }
        reversed = !reversed;
        indices = nextIndices;
    }
    return false;
}

static inline bool ResolveLineStrip(unsigned char* base, const STempStripsUniqueId* id,
    unsigned int mask, ZRenderD3DMeshRecord*& record, unsigned int& start)
{
    record = StripMesh(base, id);
    start = StripStart(id);
    return (record->lColiBits & mask) != 0;
}

bool ZCollisionWintel::CheckLineCollision(const STempStripsUniqueId* id, const float* position,
    const float* direction, bool bothSides, unsigned int mask) const
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DMeshRecord* prim;
    unsigned int start;
    if (!ResolveLineStrip(base, id, mask, prim, start))
        return false;
    bool reversed = StripReversed(id);
    ZRenderD3DMeshVertex* vertices = prim->Vertices(base);
    return CheckSubStripLineCollision(vertices, start, StripLength(id), reversed, position, direction,
        bothSides, prim->Indices(base) + start);
}

static __forceinline bool TestTriangle(SExtendedImpactInfo* impact, const ZRenderD3DMeshVertex* vertices,
    const unsigned short* indices, int second, int third, const float* position, const float* direction,
    bool bothSides, unsigned int i, float& t)
{
    if (IntersectTriangleAndLine(position, direction, vertices[indices[0]].position,
        vertices[indices[second]].position, vertices[indices[third]].position, t, bothSides)
        && t >= 0.0f && t < impact->fPercent && t <= 1.0f)
    {
        impact->fPercent = t;
        // VC6 reloads each index for every component of the impact.
        impact->vP1[0] = vertices[indices[0]].position[0];
        impact->vP1[1] = vertices[indices[0]].position[1];
        impact->vP1[2] = vertices[indices[0]].position[2];
        impact->vP2[0] = vertices[indices[second]].position[0];
        impact->vP2[1] = vertices[indices[second]].position[1];
        impact->vP2[2] = vertices[indices[second]].position[2];
        impact->vP3[0] = vertices[indices[third]].position[0];
        impact->vP3[1] = vertices[indices[third]].position[1];
        impact->vP3[2] = vertices[indices[third]].position[2];
        impact->lTriangleNr = i;
        return true;
    }
    return false;
}

static inline bool CalcSubStripLineCollision(SExtendedImpactInfo* impact, const ZRenderD3DMeshVertex* vertices,
    unsigned int start, unsigned int length, bool reversed, const float* position, const float* direction,
    bool bothSides, const unsigned short* table)
{
    unsigned int end = start + length;
    const unsigned short* indices = table;
    unsigned int i = start;
    float* point = impact->vPosition;
    bool hit = false;
    for (; i < end - 2; ++i)
    {
        float t;
        if (reversed)
        {
            if (TestTriangle(impact, vertices, indices, 2, 1, position, direction, bothSides, i, t))
                hit = true;
        }
        else
        {
            if (TestTriangle(impact, vertices, indices, 1, 2, position, direction, bothSides, i, t))
                hit = true;
        }
        reversed = !reversed;
        ++indices;
    }
    if (hit)
    {
        vaddscalar(point, position, direction, impact->fPercent);
        return true;
    }
    return false;
}

bool ZCollisionWintel::CalcLineCollision(SExtendedImpactInfo* impact, const STempStripsUniqueId* id,
    const float* position, const float* direction, bool bothSides, unsigned int mask) const
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    ZRenderD3DMeshRecord* prim;
    unsigned int start;
    if (ResolveLineStrip(base, id, mask, prim, start))
    {
        bool reversed = StripReversed(id);
        ZRenderD3DMeshVertex* vertices = prim->Vertices(base);
        if (CalcSubStripLineCollision(impact, vertices, start, StripLength(id), reversed,
            position, direction, bothSides, prim->Indices(base) + start))
        {
            impact->m_HitCache.lIdLo = (static_cast<unsigned int>(impact->lTriangleNr) << 16) | 3;
            impact->m_HitCache.lIdHi = id->lIdHi;
            return true;
        }
    }
    return false;
}

bool ZCollisionWintel::CalcLineCollision(SExtendedImpactInfo* impact, unsigned int handle, const float* position,
    const float* direction, bool bothSides, unsigned int mask) const
{
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    bool any = false;
    while (handle)
    {
        ZRenderD3DMeshRecord* prim = reinterpret_cast<ZRenderD3DMeshRecord*>(base + handle);
        if (!(prim->lColiBits & mask))
        {
            handle = prim->lNextPrim;
            continue;
        }
        ZRenderD3DMeshVertex* vertices = prim->Vertices(base);
        unsigned short* indices = prim->Indices(base);
        unsigned int strips = *indices++;
        for (unsigned int strip = 0; strip < strips; ++strip)
        {
            unsigned int length = *indices++;
            if (CalcSubStripLineCollision(impact, vertices, 0, length, false, position, direction, bothSides, indices))
            {
                impact->m_HitCache.lId = 0;
                any = true;
            }
            indices += length;
        }
        handle = prim->lNextPrim;
    }
    return any;
}

bool ZCollisionWintel::CheckSphereCollision(unsigned int handle, unsigned char mask, const float* center,
    const float* matrix, const float* size) const
{
    M33 transform;
    MakeSphereTransform(transform, matrix, size);
    unsigned char* base = g_pSysInterface->m_renderer->m_primBuffer;
    while (handle)
    {
        ZRenderD3DMeshRecord* prim = reinterpret_cast<ZRenderD3DMeshRecord*>(base + handle);
        handle = prim->lNextPrim;
        if (!(prim->lColiBits & mask))
            continue;
        ZRenderD3DMeshVertex* vertices = prim->Vertices(base);
        unsigned short* indices = prim->Indices(base);
        unsigned int strips = *indices++;
        for (unsigned int i = 0; i < strips; ++i)
        {
            unsigned int count = *indices++;
            for (unsigned int j = 0; j < count - 2; ++j)
            {
                if (PolySphColl(center, transform, vertices[indices[0]].position,
                    vertices[indices[1]].position, vertices[indices[2]].position))
                    return true;
                ++indices;
            }
            indices += 2;
        }
    }
    return false;
}

unsigned int ZCollisionWintel::GetPrimFromStripUniqueId(const STempStripsUniqueId* id) const
{
    return id->lIdHi;
}

STempStrips* ZCollisionWintel::GetStripsFromPrim(unsigned int first)
{
    ZRenderD3DMeshRecord* prim = static_cast<ZRenderD3DMeshRecord*>(
        g_pSysInterface->m_renderer->m_frame->GetPrimData(first));
    if (prim->lType != SPrimHeader::Strip)
        return 0;
    STempStrips* head = 0;
    unsigned int handle = first;
    do
    {
        ZRenderD3DMeshVertex* vertices = prim->Vertices(g_pSysInterface->m_renderer->m_frame);
        unsigned short* table = prim->Indices(g_pSysInterface->m_renderer->m_frame);
        unsigned int total = 0;
        unsigned short* indices = table + 1;
        for (unsigned int i = 0; i < *table; ++i)
        {
            total += *indices;
            indices += *indices + 1;
        }

        STempStrips* strips = new STempStrips;
        strips->pNext = head;
        head = strips;
        unsigned int count = *table;
        strips->lNrEntries = total;
        strips->pVertices = new float[total * 3];
        strips->pLengths = new unsigned int[count];
        strips->pUniqueId = new STempStripsUniqueId[total];
        strips->lNrStrips = count;
        float* dest = strips->pVertices;
        indices = table + 1;
        unsigned int index = 0;
        for (unsigned int stripIndex = 0; stripIndex < count; ++stripIndex)
        {
            unsigned int length = *indices++;
            strips->pLengths[stripIndex] = length;
            for (unsigned int j = 0; j < length; ++j)
            {
                strips->pUniqueId[index].lIdHi = handle;
                strips->pUniqueId[index].lIdLo = ((indices - table) << 16) | ((j & 1) << 31);
                vcpy(dest, vertices[*indices++].position);
                dest += 3;
                ++index;
            }
        }
        handle = prim->lNextPrim;
        if (!handle)
            break;
        prim = static_cast<ZRenderD3DMeshRecord*>(
            g_pSysInterface->m_renderer->m_frame->GetPrimData(handle));
    } while (prim);
    return head;
}

void ZCollisionWintel::CreateSubStripId(STempStripsUniqueId* out, const STempStripsUniqueId* source,
    unsigned int mask) const
{
    out->lIdLo = source->lIdLo | mask;
    out->lIdHi = source->lIdHi;
}
