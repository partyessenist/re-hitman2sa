#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c3_3LaserDoor.cpp"

#include "engine/eventsbase/checkinside.h"

#pragma pack(push, 1)
class CCheckInside2 : public CBaseEvent<ZGEOM>
{
public:
    CCheckInside2();
    void ReadInput(DBREAD&);
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    ZGEOM* GetTrackObj();
    virtual void TimeUpdate();
    void CheckInsideGeom(ZGEOM*);
    void CheckInsideList(ZLIST*);
    virtual void SendMessage(unsigned short);

    SCheckInside m_state;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CheckInside2_ClassInfo(
    "ZGEOM_CheckInside2", sizeof(CCheckInside2), 0, "CheckInside2", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCheckInside2>::AllocOne);

CCheckInside2::CCheckInside2()
{
    m_state.m_first = true;
    m_state.m_inside = false;
    m_state.m_getFollowGeom = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 19);
}

typedef CCheckInside2 CheckInsideEvent;
static const bool saveTrack = false;
static const bool skipInactiveActors = true;
#include "engine/eventsbase/checkinside.inl"
