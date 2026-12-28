#include "zgroup_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"

// Both Windows builds register this class as a ZGROUP. The earlier base
// is four bytes larger and the mask query is at +0x320 instead of +0x2a8.
// The file and member names remain provisional.
#pragma pack(push, 1)
class ZBOXGATEGROUP : public ZGROUP
{
public:
    enum { TypeID = 0x100028 };
    ZBOXGATEGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZBOXGATEGROUP();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    virtual unsigned int GetSideMask(const float* point);

    V3 m_min;
    V3 m_max;
    unsigned int m_sideMask;
    unsigned int m_unknown_0078;
    bool m_hasGates;
};
#pragma pack(pop)

__declspec(dllexport) ZGEOMCLASSINFO ZBOXGATEGROUP_ClassInfo("ZBOXGATEGROUP", sizeof(ZBOXGATEGROUP), "ZGROUP", ZBOXGATEGROUP::TypeID, 0, 0,
    ZGEOMAllocator<ZBOXGATEGROUP>::AllocOne);

ZBOXGATEGROUP::ZBOXGATEGROUP(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    vset(m_min, 0.0f, 0.0f, 0.0f);
    vset(m_max, 0.0f, 0.0f, 0.0f);
    m_sideMask = 0;
    m_unknown_0078 = 0;
    m_hasGates = false;
}

ZBOXGATEGROUP::~ZBOXGATEGROUP()
{
}

void ZBOXGATEGROUP::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->NextBlock();
}

void ZBOXGATEGROUP::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
}

unsigned int ZBOXGATEGROUP::GetSideMask(const float* point)
{
    unsigned int result = 0;
    if (point[0] <= m_min[0])
        result |= 1;
    else if (point[0] >= m_max[0])
        result |= 2;
    if (point[1] <= m_min[1])
        result |= 4;
    else if (point[1] >= m_max[1])
        result |= 8;
    if (point[2] <= m_min[2])
        result |= 16;
    else if (point[2] >= m_max[2])
        result |= 32;
    return result;
}

void ZBOXGATEGROUP::ClassInit()
{
    V3 Max = { -1e38f, -1e38f, -1e38f };
    V3 Min = { 1e38f, 1e38f, 1e38f };
    V3 center, size;
    for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
    {
        ZGEOM* object = geom->m_pExtraGeom;
        if (object->m_classInfo->Type() == ZBOXGATEGROUP::TypeID)
        {
            CenterInParent(center, object);
            vmax(Max, center);
            vmin(Min, center);
            m_hasGates = true;
        }
    }

    if (!m_hasGates)
        return;

    V3 extent;
    vsub(extent, Max, Min);
    vscalar(size, m_pBaseGeom->Size(), 0.5f);
    vmax(extent, size);
    vscalar(extent, 0.5f);
    vscalar(size, extent, 0.7f);
    vset(Min, -1e38f, -1e38f, -1e38f);
    vset(Max, 1e38f, 1e38f, 1e38f);
    vneg(m_min, size);
    vcpy(m_max, size);

    for (ZBaseGeom* child = m_first; ForGroupsCheck(child); child = child->Next)
    {
        ZGEOM* object = child->m_pExtraGeom;
        if (object->m_classInfo->Type() != ZBOXGATEGROUP::TypeID)
            continue;
        ZBOXGATEGROUP* gate = static_cast<ZBOXGATEGROUP*>(object);
        vcpy(size, gate->m_pBaseGeom->Size());
        TransformBox(gate->m_pBaseGeom->Mat(), size);
        CenterInParent(center, gate);
        vsub(center, m_pBaseGeom->Cen());
        V3 high, low;
        vadd(high, center, size);
        vsub(low, center, size);
        unsigned int mask = GetSideMask(center);
        if ((mask & 1) && Min[0] < high[0])
            Min[0] = high[0];
        if ((mask & 2) && Max[0] > low[0])
            Max[0] = low[0];
        if ((mask & 4) && Min[1] < high[1])
            Min[1] = high[1];
        if ((mask & 8) && Max[1] > low[1])
            Max[1] = low[1];
        if ((mask & 16) && Min[2] < high[2])
            Min[2] = high[2];
        if ((mask & 32) && Max[2] > low[2])
            Max[2] = low[2];
        gate->m_sideMask = mask;
    }
    vcpy(m_min, Min);
    vcpy(m_max, Max);
}
