#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\zhitman2visible.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zlist_inline.h"
#include "hitman2/characters/zhitman2.h"

#pragma pack(push, 1)
class CCheckVisibleZPlayerSnooper : public CBaseEvent<ZHITMAN2>
{
public:
    CCheckVisibleZPlayerSnooper();
    virtual ~CCheckVisibleZPlayerSnooper();
    virtual void Init(ZHITMAN2*, DBREAD&);
    virtual void End();
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned short m_visiblePing;
    unsigned int m_items[2];
    bool m_changing;
    bool m_dragging;
    bool m_killAction;
    bool m_flag;
    unsigned int m_trackLinkObjects;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZHITMAN2_CheckVisibleZPlayerSnooper_ClassInfo(
    "ZHITMAN2_CheckVisibleZPlayerSnooper", sizeof(CCheckVisibleZPlayerSnooper), 0,
    "CheckVisibleZPlayerSnooper", "ZHITMAN2",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCheckVisibleZPlayerSnooper>::AllocOne);

CCheckVisibleZPlayerSnooper::CCheckVisibleZPlayerSnooper()
{
    m_items[0] = m_items[1] = 0;
    m_changing = false;
    m_dragging = false;
    m_killAction = false;
    m_flag = false;
    m_visiblePing = REH2_REGISTER_MESSAGE("Msg_SendVisiblePing", 19);
}

CCheckVisibleZPlayerSnooper::~CCheckVisibleZPlayerSnooper()
{
}

void CCheckVisibleZPlayerSnooper::Init(ZHITMAN2*, DBREAD&)
{
    m_trackLinkObjects = g_pSysInterface->m_engine->GeomPtrToRef(FindNamedList("TrackLinkObjects"));
}

void CCheckVisibleZPlayerSnooper::End()
{
}

void CCheckVisibleZPlayerSnooper::FrameUpdate()
{
    bool changed = false;
    unsigned int items[2];
    items[0] = g_pSysInterface->m_engine->GeomPtrToRef(m_geom->GetLHandItem());
    items[1] = g_pSysInterface->m_engine->GeomPtrToRef(m_geom->GetRHandItem());
    for (int i = 0; i < 2; ++i)
    {
        if (items[i] != m_items[i])
        {
            m_items[i] = items[i];
            changed = true;
        }
    }

    bool state = false;
    if (m_geom->GetStatus() & MoveKillAction)
        state = true;
    if (m_killAction != state)
    {
        m_killAction = state;
        if (state)
            changed = true;
    }
    state = false;
    if (m_geom->IsChangingClothes())
        state = true;
    if (m_changing != state)
    {
        m_changing = state;
        if (state)
            changed = true;
    }
    state = false;
    if (m_geom->GetStatus() & MoveDragBody)
        state = true;
    if (m_dragging != state)
    {
        m_dragging = state;
        if (state)
            changed = true;
    }
    if (changed)
        m_geom->SendCommand(m_trackLinkObjects, m_visiblePing,
            reinterpret_cast<void*>(g_pSysInterface->m_engine->GeomPtrToRef(m_geom)));
}

bool CCheckVisibleZPlayerSnooper::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_items[0] << m_items[1];
    *save << m_changing;
    *save << m_dragging;
    *save << m_killAction;
    *save << m_flag;
    *save << m_trackLinkObjects;
    return true;
}

bool CCheckVisibleZPlayerSnooper::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *load >> m_items[0] >> m_items[1];
    *load >> m_changing;
    *load >> m_dragging;
    *load >> m_killAction;
    *load >> m_flag;
    *load >> m_trackLinkObjects;
    return true;
}
