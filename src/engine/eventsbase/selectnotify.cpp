#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\selectnotify.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/system/uprintf.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsextend/zplayer.h"

#pragma pack(push, 1)
class ZSelectNotify : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void End();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void Select(int step);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);

    unsigned int m_cameraList;
    unsigned short m_follow;
    int m_index;
    unsigned short m_choice;
    unsigned int m_selected;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_SelectNotify_ClassInfo(
    "ZLIST_SelectNotify", sizeof(ZSelectNotify), 0, "SelectNotify", "ZLIST",
    10, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZSelectNotify>::AllocOne);

void ZSelectNotify::Init(ZLIST*, DBREAD&)
{
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("CameraControlList", &ref);
    m_cameraList = ref;
    m_follow = REH2_REGISTER_MESSAGE("CamFollowGeom", 16);
    m_index = 100000;
    m_choice = REH2_REGISTER_MESSAGE("MSG_CHOICEMADE", 18);
    m_selected = 0;
}

void ZSelectNotify::End()
{
}

bool ZSelectNotify::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_cameraList;
    *game << m_follow;
    *game << m_index;
    *game << m_choice;
    *game << m_selected;
    return true;
}

bool ZSelectNotify::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_cameraList;
    *game >> m_follow;
    *game >> m_index;
    *game >> m_choice;
    *game >> m_selected;
    return true;
}

// The earlier Windows keyboard path called Select. FrameUpdate in the
// retail build only uses m_index and the externally supplied choice.
inline void ZSelectNotify::Select(int step)
{
    if (m_geom->m_refs->Count() <= 1)
        return;

    m_index = (m_index + step + m_geom->m_refs->Count()) % m_geom->m_refs->Count();
    unsigned int ref = m_geom->m_refs->GetRefNr(m_index);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom)
    {
        m_geom->m_refs->Remove(ref);
        Select(step);
    }
    else
        REH2_UPRINTF("Following geom %s", (char*)geom->CalcTotalName(true));
}

void ZSelectNotify::FrameUpdate()
{
    RefRun iter;
    if (!m_selected)
    {
        int index = 0;
        if (m_geom->m_refs)
        {
            m_geom->m_refs->RunInitNxtRef(&iter);
            for (unsigned int ref = m_geom->m_refs->RunNxtRef(&iter); iter._RunPtr;
                 ref = m_geom->m_refs->RunNxtRef(&iter))
            {
                ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (geom)
                {
                    if (geom->IsDerivedFrom(ZPlayer::TypeID))
                    {
                        m_index = index;
                        break;
                    }
                    ++index;
                }
            }
        }
    }

    m_geom->m_refs->Count();
    unsigned int selection = m_geom->m_refs->GetRefNr(m_index);
    if (selection != m_selected)
    {
        ZLIST* list = (ZLIST*)g_pSysInterface->m_engine->GeomRefToPtr(m_cameraList);
        if (list)
        {
            if (list->m_refs)
            {
                list->m_refs->RunInitNxtRef(&iter);
                for (unsigned int id = list->m_refs->RunNxtRef(&iter); iter._RunPtr;
                     id = list->m_refs->RunNxtRef(&iter))
                {
                    ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(id);
                    camera->CallEvents(EventType::Command, (void*)selection, m_follow, 0);
                }
            }
            m_selected = selection;
        }
    }
}

int ZSelectNotify::Command(unsigned short command, void* data)
{
    if (command == m_choice)
        m_index = (int)data;
    return 0;
}
