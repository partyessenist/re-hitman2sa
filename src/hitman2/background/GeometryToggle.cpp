#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\GeometryToggle.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/reftab.h"

#pragma pack(push, 1)
class CGeometryToggle : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void Load2();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    CGeometryToggle();
    virtual void ToggleGeometry(bool);

    REFTAB32 m_enabled;
    REFTAB32 m_disabled;
    unsigned short m_toggle;
    bool m_active;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_GeometryToggle_ClassInfo(
    "ZGEOM_GeometryToggle", sizeof(CGeometryToggle), 0, "GeometryToggle", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CGeometryToggle>::AllocOne);

CGeometryToggle::CGeometryToggle() : m_active(true)
{
}

void CGeometryToggle::Init(ZGEOM*, DBREAD& input)
{
    input.GetRefTab(&m_enabled);
    input.GetRefTab(&m_disabled);
}

void CGeometryToggle::Init2()
{
    m_toggle = REH2_REGISTER_MESSAGE("ToggleLists", 44);
    ToggleGeometry(m_active);
}

void CGeometryToggle::Load2()
{
    m_toggle = REH2_REGISTER_MESSAGE("ToggleLists", 50);
    ToggleGeometry(m_active);
}

bool CGeometryToggle::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_enabled;
    *game << m_disabled;
    *game << m_active;
    return true;
}

bool CGeometryToggle::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_enabled;
    *game >> m_disabled;
    *game >> m_active;
    return true;
}

int CGeometryToggle::Command(unsigned short message, void*)
{
    if (message == m_toggle)
    {
        m_active = !m_active;
        ToggleGeometry(m_active);
    }
    return 0;
}

static inline void ActivateList(REFTAB* list, bool active, bool reverse)
{
    if (list)
    {
        RefRun it;
        list->RunInitNxtRef(&it);
        for (unsigned int ref = list->RunNxtRef(&it); it._RunPtr; ref = list->RunNxtRef(&it))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom)
            {
                if (active)
                {
                    if (reverse)
                        geom->MakeInactive();
                    else
                        geom->MakeActive();
                }
                else
                {
                    if (reverse)
                        geom->MakeActive();
                    else
                        geom->MakeInactive();
                }
            }
        }
    }
}

void CGeometryToggle::ToggleGeometry(bool active)
{
    ActivateList(&m_enabled, active, false);
    ActivateList(&m_disabled, active, true);
}
