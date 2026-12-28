#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsextend/zplayer.h"

// Earlier Windows registration. Source and field names remain provisional.
#pragma pack(push, 1)
class CTelePortList : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void FrameUpdate();
    void Teleport(int step);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned int m_index;
    unsigned int m_key;
    REF m_object;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_TeleportList_ClassInfo(
    "ZLIST_TeleportList", sizeof(CTelePortList), 0, "TeleportList", "ZLIST",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CTelePortList>::AllocOne);

void CTelePortList::Init(ZLIST*, DBREAD& input)
{
    m_key = input;
    m_object = input;
    m_index = 0;
}

void CTelePortList::FrameUpdate()
{
}

// The earlier PC FrameUpdate calls this helper with 1 or -1.
// The unsigned remainder also applies when decrementing index zero.
inline void CTelePortList::Teleport(int step)
{
    REFTAB* refs = m_geom->m_refs;
    if (refs->Count())
    {
        m_index = (m_index + step) % refs->Count();
        REF ref = refs->GetRefNr(m_index);
        ZGEOM* destination = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(m_object);
        if (destination && object)
        {
            float matrix[9], position[3];
            destination->GetRootTM(matrix, position);
            if (object->IsDerivedFrom(ZPlayer::TypeID))
                static_cast<ZPlayer*>(object)->MoveToMatPos(matrix, position);
            else
                object->SetRootTM(matrix, position);
        }
    }
}

bool CTelePortList::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_key;
    *game << m_object;
    *game << m_index;
    return true;
}

bool CTelePortList::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_key;
    *game >> m_object;
    *game >> m_index;
    return true;
}
