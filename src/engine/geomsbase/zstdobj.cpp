#include "zstdobj.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"

__declspec(dllexport) ZGEOMCLASSINFO ZSTDOBJ_ClassInfo("ZSTDOBJ", sizeof(ZSTDOBJ), "ZGEOM", ZSTDOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZSTDOBJ>::AllocOne);

ZSTDOBJ::ZSTDOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base)
{
}

ZSTDOBJ::~ZSTDOBJ()
{
}

eGlobalTreeType ZSTDOBJ::GetBoundTreeType()
{
    return GT_StdObjs;
}

bool ZSTDOBJ::RequestCustomDraw()
{
    if (m_classInfo->Type() != ZSTDOBJ::TypeID)
        m_control |= CustomDraw;
    return ZGEOM::RequestCustomDraw();
}

void ZSTDOBJ::DispBound(bool OnOff)
{
    ZSTDOBJ::Select(OnOff);
    if (!(m_control & DisplayOptions))
        m_control &= ~Displayed;
}

void ZSTDOBJ::Select(bool OnOff)
{
    ZGEOM::Select(OnOff);
    if (!(m_control & DisplayOptions))
        m_control &= ~Displayed;
}

bool ZSTDOBJ::ChkLineColi(COLI* coli, bool flag)
{
    float position[3], direction[3];
    vcpy(position, coli->lp);
    vcpy(direction, coli->ln);
    SExtendedImpactInfo impact;
    impact.fPercent = 1.0f;
    ZBaseGeom* geom = m_pBaseGeom;
    if (!g_pSysInterface->m_renderer->m_collision->CalcLineCollision(
            &impact, geom, position, direction, coli->m_bBothSides, ~0u))
        return false;

    coli->ColiRef = g_pSysInterface->m_engine->GeomPtrToRef(impact.pBaseGeom);
    coli->t = impact.fPercent;
    vcpy(coli->cp, impact.vPosition);
    coli->m_HitCache = impact.m_HitCache;
    return true;
}

void ZSTDOBJ::ClassInit()
{
    if (m_pBaseGeom->Control() & BaseGeomControl::HasDynamicParent)
        m_pBaseGeom->SetControl(BaseGeomControl::LightListDirty, 0);
}

void ZSTDOBJ::CalcCenSize()
{
    m_pBaseGeom->CalcCenSize(true);
}

bool ZSTDOBJ::CheckBoxInside(const float* matrix, const float* center, const float* size)
{
    unsigned int handle = m_pBaseGeom->Prim();
    return g_pSysInterface->m_renderer->m_frame->CheckBoxInsidePrim(
        handle, matrix, center, size);
}

bool ZSTDOBJ::CheckPointInside(const float* point, float margin) const
{
    unsigned int handle = m_pBaseGeom->Prim();
    return g_pSysInterface->m_renderer->m_frame->CheckPointInsidePrim(
        handle, point, margin);
}

char* ZStdObjParameters =
    "@bool Background=1;"
    "@bool Shot=1;"
    "@bool Coli3=0;"
    "@bool NoWalk=0;"
    "@bool BlockSight=1;"
    "bool Invisible=0;"
    "@bool RealtimeLight=0;"
    "@bool CastShadow=0;"
    "@bool ReveiveShadow=1;"
    "@bool bPathFinderIgnore=false;";
