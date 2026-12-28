#include "zprimitive.h"
#include "engine/classinfo.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/baseprim.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomcenter.h"

__declspec(dllexport) ZGEOMCLASSINFO ZBoxPrimitive_ClassInfo("ZBoxPrimitive", sizeof(ZBoxPrimitive), "ZSTDOBJ", ZBoxPrimitive::TypeID, 0, 0,
    ZGEOMAllocator<ZBoxPrimitive>::AllocOne);

ZBoxPrimitive::ZBoxPrimitive(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    vset(m_size, 10, 10, 10);
    m_pBaseGeom->SetPrim(0);
}

void ZBoxPrimitive::CalcCenSize()
{
    SetClampedBounds(this, m_size);
}

bool ZBoxPrimitive::CheckPointInside(const float* point, float margin) const
{
    if (fast_fabs(point[0]) <= m_size[0] - margin &&
        fast_fabs(point[1]) <= m_size[1] - margin &&
        fast_fabs(point[2]) <= m_size[2] - margin)
        return true;
    return false;
}

bool ZBoxPrimitive::CheckBoxInside(const float* matrix, const float* center, const float* size)
{
    float origin[3] = { 0.0f, 0.0f, 0.0f };
    float axes[9];
    mreset(axes);
    return rectBoxColi(axes, origin, m_size, matrix, center, size);
}

void ZBoxPrimitive::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_pBaseGeom->Control() & BaseGeomControl::Invisible)
        return;
    render->DrawScaledPrim(BasePrim::BoxPrimitive, matrix, position, m_pBaseGeom->Size());
    if (m_control & Selected)
    {
        float size[3] = { 1.0f, 1.0f, 1.0f };
        vadd(size, m_pBaseGeom->Size());
        render->DrawSelectGeomPrim(matrix, position, size);
    }
}

void ZBoxPrimitive::CopyData(const ZGEOM* source)
{
    ZGEOM::CopyData(source);
    vcpy(m_size, static_cast<const ZBoxPrimitive*>(source)->m_size);
    Display(true);
}

void ZBoxPrimitive::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->Get(&m_size[0], 1);
    block->Get(&m_size[1], 1);
    block->Get(&m_size[2], 1);
    block->NextBlock();
    Display(true);
}

char* ZBoxPrimitiveParameters =
    "float scaleX=10;"
    "float scaleY=10;"
    "float scaleZ=10;";
