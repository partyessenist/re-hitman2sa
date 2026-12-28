#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\checkside.cpp"

#include "engine/geomsbase/geomcenter.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/system/uprintf.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/eventsbase/checktrack_inline.h"

// Windows registration and source path. The earlier export names CCheckSide.
#pragma pack(push, 1)
class CCheckSide : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void TimeUpdate();
    virtual void SendMessage(unsigned short);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    REF m_track;
    REF m_target;
    unsigned short m_positive;
    unsigned short m_negative;
    bool m_positiveSide;
    bool m_hide;
    bool m_followCamera;
    bool m_listBroadcast;
    REF m_camera;
    unsigned short m_getFollowGeom;
    bool m_invertDirection;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CheckSide_ClassInfo(
    "ZGEOM_CheckSide", sizeof(CCheckSide), 0, "CheckSide", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCheckSide>::AllocOne);

void CCheckSide::Init(ZGEOM*, DBREAD& input)
{
    m_track = static_cast<REF>(input);
    m_target = static_cast<REF>(input);
    m_positive = static_cast<unsigned short>(input);
    m_negative = static_cast<unsigned short>(input);
    ReadCheckFlags(input, m_hide, m_followCamera, m_listBroadcast);
    m_invertDirection = static_cast<int>(input) != 0;
    if (!m_target)
        m_target = ReadSceneCom("HitmanGround");
    m_positiveSide = true;
    m_camera = ReadSceneCom("MainCamera");
    m_getFollowGeom = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 32);
    if (m_hide)
        m_geom->Hide(true);
    if (!g_pSysInterface->m_engine->GeomRefToPtr(m_track) && !m_followCamera)
    {
        REH2_UPRINTF("WARNING: Track object is NULL for CheckSide rout on %s", m_geom->CalcTotalName(true));
        Remove();
        return;
    }
    if (m_followCamera && !g_pSysInterface->m_engine->GeomRefToPtr(m_camera))
        Remove();
}

void CCheckSide::TimeUpdate()
{
    ZGEOM* track = 0;
    if (!m_followCamera)
        track = g_pSysInterface->m_engine->GeomRefToPtr(m_track);
    else
    {
        track = GetCheckFollowGeom(m_camera, m_getFollowGeom);
        if (!track)
            track = ReadSceneGeom<ZGEOM>("HitmanGround");
    }

    if (!track)
        return;
    float point[3];
    CenterInLocal(point, track, m_geom);
    if (m_invertDirection)
        point[2] = -point[2];
    if (0.0f < point[2])
    {
        if (!m_positiveSide)
        {
            m_positiveSide = true;
            SendMessage(m_positive);
        }
    }
    else if (m_positiveSide)
    {
        m_positiveSide = false;
        SendMessage(m_negative);
    }
}

typedef CCheckSide CheckEvent;
#include "engine/eventsbase/checkevent.inl"

bool CCheckSide::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_track;
    *save << m_target;
    *save << m_positive;
    *save << m_negative;
    *save << m_hide;
    *save << m_followCamera;
    *save << m_listBroadcast;
    *save << m_invertDirection;
    *save << m_positiveSide;
    return true;
}

bool CCheckSide::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    *load >> m_track;
    *load >> m_target;
    *load >> m_positive;
    *load >> m_negative;
    *load >> m_hide;
    *load >> m_followCamera;
    *load >> m_listBroadcast;
    *load >> m_invertDirection;
    *load >> m_positiveSide;
    m_camera = ReadSceneCom("MainCamera");
    m_getFollowGeom = REH2_REGISTER_MESSAGE("MainCameraControl_GetFollowGeom", 150);
    return true;
}
