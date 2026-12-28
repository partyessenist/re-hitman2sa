#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/ccom.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/geomsbase/zprimitive.h"
#include "engine/geomsbase/zgroup.h"
#include "tracklnk_hm2.h"

#pragma pack(push, 1)
class CDisableFrmUpdBox : public CBaseEvent<ZBoxPrimitive>
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void TimeUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void ReadInput(DBREAD&);

    unsigned int m_count;
    unsigned int m_player;
    unsigned int* m_refs;
    bool m_disableInside;
    bool m_disabled;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZBoxPrimitive_DisableFrmUpdBox_ClassInfo(
    "ZBoxPrimitive_DisableFrmUpdBox", sizeof(CDisableFrmUpdBox), 0, "DisableFrmUpdBox", "ZBoxPrimitive",
    0, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CDisableFrmUpdBox>::AllocOne);

void CDisableFrmUpdBox::Init(ZBoxPrimitive*, DBREAD& input)
{
    ReadInput(input);
    m_disabled = false;
}

void CDisableFrmUpdBox::TimeUpdate()
{
    ZGEOM* player = g_pSysInterface->m_engine->GeomRefToPtr(m_player);
    bool disable = CenterInsideBox(m_geom, player);
    if (!m_disableInside)
        disable = !disable;
    if (disable)
    {
        if (!m_disabled)
        {
            m_disabled = true;
            for (unsigned int i = 0; i < m_count; ++i)
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_refs[i]);
                if (geom && (!geom->IsDerivedFrom(ZTRACKLNKHM2::TypeID) || static_cast<ZTRACKLNKHM2*>(geom)->MayDisable()))
                    geom->DisableClassCall(EventType::FrameUpdate);
            }
        }
    }
    else if (m_disabled)
    {
        m_disabled = false;
        for (unsigned int i = 0; i < m_count; ++i)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_refs[i]);
            if (geom)
                geom->EnableClassCall(EventType::FrameUpdate, 0);
        }
    }
}

bool CDisableFrmUpdBox::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_disabled;
    return true;
}

bool CDisableFrmUpdBox::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    *game >> m_disabled;
    return true;
}

void CDisableFrmUpdBox::ReadInput(DBREAD& input)
{
    m_disableInside = static_cast<int>(input) != 0;
    REFTAB32 objects;
    input.GetRefTab(&objects);
    m_refs = new unsigned int[objects.Count()];
    m_count = 0;
    RefRun it;
    objects.RunInitNxtRef(&it);
    for (unsigned int ref = objects.RunNxtRef(&it); it._RunPtr; ref = objects.RunNxtRef(&it))
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!geom)
            continue;
        if (geom->IsDerivedFrom(ZGROUP::TypeID))
        {
            ZGEOM* ground = static_cast<ZGROUP*>(geom)->FindGeom("Ground", 0);
            if (!ground)
                continue;
            ref = g_pSysInterface->m_engine->GeomPtrToRef(ground);
        }
        m_refs[m_count++] = ref;
    }
    m_player = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround");
}
