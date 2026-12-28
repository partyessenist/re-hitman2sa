#define REH2_INLINE_TIME_CONVERSION
#include "hitman2/camera/hm2sniperscope.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/sceneobject_inline.h"
#include "engine/zstdlib/reftab.h"
#include "engine/system/newwithref.h"

#pragma pack(push, 1)
class ZHM2SniperScope : public CBaseEvent<ZGEOM>
{
public:
    ZHM2SniperScope();
    virtual void Init(ZGEOM* geom, DBREAD& input);
    virtual void End();
    virtual void AddSniperScopeInfoToList(HM2SniperScopeInfo* info);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();

    HM2SniperScopeInfo m_info;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_SniperScope_ClassInfo(
    "ZGEOM_SniperScope", sizeof(ZHM2SniperScope), 0, "SniperScope", "ZGEOM",
    1000, EventType::Init | EventType::End | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2SniperScope>::AllocOne);

ZHM2SniperScope::ZHM2SniperScope()
{
    g_pSysInterface->m_engine->GetSceneCom()->RemoveVal("SniperScopeList", 0);
}

void ZHM2SniperScope::Init(ZGEOM* geom, DBREAD& input)
{
    m_info.overlay = input;
    m_info.shutter = input;
    m_info.indicator = input;
    m_info.recoilScale = input;
    m_info.distanceDisplay = input;
    m_info.owner = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
    AddSniperScopeInfoToList(&m_info);
}

static inline REFTAB* SniperScopeList()
{
    REF ref = ReadSceneCom("SniperScopeList");
    return ref ? static_cast<REFTAB*>(ResolveReference(ref)) : 0;
}

void ZHM2SniperScope::End()
{
    REFTAB* list = SniperScopeList();
    if (list && g_pSysMem->SubLink(list))
        delete list;
}

void ZHM2SniperScope::AddSniperScopeInfoToList(HM2SniperScopeInfo* info)
{
    REFTAB* list = SniperScopeList();
    if (list)
        g_pSysMem->AddLink(list);
    else
    {
        list = AllocateWithRef<REFTAB>();
        new (list) REFTAB(4, 0);
        SetSceneObjectRef("SniperScopeList", list);
    }
    list->Add((unsigned int)info);
    g_pSysInterface->m_engine->GeomRefToPtr(info->overlay)->Parent()->Hide(true);
}

bool ZHM2SniperScope::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    save->Add(&m_info, sizeof(m_info));
    return true;
}

bool ZHM2SniperScope::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    load->Get(&m_info, sizeof(m_info));
    return true;
}

void ZHM2SniperScope::Load2()
{
    AddSniperScopeInfoToList(&m_info);
}
