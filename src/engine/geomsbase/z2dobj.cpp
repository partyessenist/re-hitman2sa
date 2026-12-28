#include "z2dobj.h"
#include "engine/zstdlib/dblk.h"

#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/drawing/renderbase.h"

__declspec(dllexport) ZGEOMCLASSINFO Z2DOBJ_ClassInfo("Z2DOBJ", sizeof(Z2DOBJ),
    "ZSTDOBJ", Z2DOBJ::TypeID, 0, 0, ZGEOMAllocator<Z2DOBJ>::AllocOne);

Z2DOBJ::Z2DOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_fixedAxes = false;
}

Z2DOBJ::~Z2DOBJ()
{
}

void Z2DOBJ::CopyData(const ZGEOM* source)
{
    if (source->m_classInfo->Type() == Z2DOBJ::TypeID)
        m_fixedAxes = static_cast<const Z2DOBJ*>(source)->m_fixedAxes;
    ZGEOM::CopyData(source);
}

void Z2DOBJ::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    unsigned int value;
    block->Get(&value, 1);
    if (value == 0 || value == 1)
        m_fixedAxes = value != 0;
    else
        m_fixedAxes = false;
    block->NextBlock();
}

void Z2DOBJ::CalcCenSize()
{
    ZSTDOBJ::CalcCenSize();
    const float* size = m_pBaseGeom->Size();
    float extents[3];
    UniformExtents(extents, size);
    m_pBaseGeom->SetSize(extents);
}

static inline void SpriteMatrix(float* axes, const float* matrix, bool fixed)
{
    if (fixed || matrix[5] > 0.99f || matrix[5] < -0.99f)
        mreset(axes);
    else
    {
        vset(axes, 0.0f, 0.0f, 1.0f);
        vcross(axes + 6, matrix + 3, axes);
        vnorm(axes + 6);
        vcross(axes + 3, axes, axes + 6);
    }
}

void Z2DOBJ::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (!m_pBaseGeom->Prim())
        return;

    float axes[9];
    SpriteMatrix(axes, matrix, m_fixedAxes);
    render->DrawBaseGeom(m_pBaseGeom, axes, position);
    DrawHelpers(render, camera, matrix, position);
}

void Z2DOBJ::OwnerDraw(ZBaseGeom*, unsigned int, ZRender* render, ZCAMERA*,
    const float* matrix, const float* position, const void*)
{
    float local[3] = { 0.0f, 0.0f, 0.0f };
    m_pBaseGeom->GetPos(local);
    vmmul(local, matrix);
    if (matrix[8] > 0.3)
        return;
    vadd(local, position);
    float axes[9];
    SpriteMatrix(axes, matrix, m_fixedAxes);
    render->DrawBaseGeom(m_pBaseGeom, axes, local);
}
