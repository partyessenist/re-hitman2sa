#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\checkinside.cpp"

#include "engine/eventsbase/checkinside.h"

#pragma pack(push, 1)
class CCheckInside : public CBaseEvent<ZGEOM>
{
public:
    CCheckInside();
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

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CheckInside_ClassInfo(
    "ZGEOM_CheckInside", sizeof(CCheckInside), 0, "CheckInside", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCheckInside>::AllocOne);

CCheckInside::CCheckInside()
{
    m_state.m_first = true;
    m_state.m_inside = false;
    m_state.m_getFollowGeom = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 17);
}

typedef CCheckInside CheckInsideEvent;
static const bool saveTrack = true;
static const bool skipInactiveActors = false;
#include "engine/eventsbase/checkinside.inl"
