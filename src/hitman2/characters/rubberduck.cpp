#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\rubberduck.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/timetype_math.inl"

#pragma pack(push, 1)
class CRubberDuck : public CBaseEvent<ZGEOM>
{
public:
    CRubberDuck();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();

    // The geometry and movement field names are provisional.
    ZGEOM* m_surface;
    float m_center[3];
    float m_radius;
    float m_floor;
    bool m_sinking;
    bool m_stopped;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RubberDuck_ClassInfo(
    "ZGEOM_RubberDuck", sizeof(CRubberDuck), 0, "RubberDuck", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CRubberDuck>::AllocOne);

CRubberDuck::CRubberDuck()
{
}

void CRubberDuck::Init(ZGEOM*, DBREAD& input)
{
    m_surface = g_pSysInterface->m_engine->GeomRefToPtr(input);
    ZGEOM* center = g_pSysInterface->m_engine->GeomRefToPtr(input);
    vcpy(m_center, center->m_pBaseGeom->Pos());
    m_radius = input;
    m_stopped = false;
    m_sinking = false;
}

bool CRubberDuck::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_surface);
    *game << m_center;
    *game << m_radius;
    *game << m_floor;
    *game << m_sinking;
    *game << m_stopped;
    return true;
}

bool CRubberDuck::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    unsigned int ref;
    *game >> ref;
    m_surface = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *game >> m_center;
    *game >> m_radius;
    *game >> m_floor;
    *game >> m_sinking;
    *game >> m_stopped;
    return true;
}

int CRubberDuck::Command(unsigned short command, void*)
{
    if (command == REH2_REGISTER_MESSAGE("ProjectileHit", 83))
    {
        COLI collision;
        collision.m_bBothSides = false;
        vcpy(collision.lp, m_geom->m_pBaseGeom->Pos());
        collision.lp[1] += 20.0;
        vset(collision.ln, 0.0f, -1.0f, 0.0f);
        vscalar(collision.ln, 100.0f);
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &collision, GT_StdObjs, GeomCollision::Background, -1, true, false))
        {
            m_floor = collision.cp[1];
            m_sinking = true;
        }
    }
    return 0;
}

void CRubberDuck::FrameUpdate()
{
    if (m_stopped)
        return;

    float position[3], offset[3], tangent[3];
    vcpy(position, m_geom->m_pBaseGeom->Pos());
    vsub(offset, position, m_center);
    if (vlen(offset) > m_radius)
    {
        vsetlen(offset, m_radius);
        vadd(position, m_center, offset);
    }
    tangent[0] = -offset[2];
    tangent[1] = 0.0f;
    tangent[2] = offset[0];
    vsetlen(tangent, 0.5f);
    vadd(position, tangent);
    if (m_sinking)
    {
        if (position[1] > m_floor)
            position[1] -= 0.5;
        else
            m_stopped = true;
    }
    else
        position[1] = m_surface->m_pBaseGeom->Pos()[1];
    m_geom->SetPos(position);

    float matrix[9], rotation[3];
    m_surface->m_pBaseGeom->GetMat(matrix);
    rotation[0] = 0.0f;
    TIMETYPE angle = MultiplyTime(g_pSysInterface->m_frameTime, TIMETYPE::FromSeconds(0.25f));
    rotation[1] = angle.secs / 1024.0f;
    rotation[2] = 0.0f;
    mrot(matrix, rotation);
    m_geom->SetMat(matrix);
}
