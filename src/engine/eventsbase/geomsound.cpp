#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\geomsound.cpp"

#include "engine/eventsbase/eventmessages.h"
#include "engine/geomsbase/zgeom.h"
#include <string.h>

// The earlier GeomSound export names CGeomSound. Member names are provisional.
#pragma pack(push, 1)
class CGeomSound : public CBaseEvent<ZGEOM>
{
public:
    typedef int (CGeomSound::*Handler)(void*);
    struct Message
    {
        const char* name;
        unsigned short id;
        Handler handler;
    };

    CGeomSound();
    virtual ~CGeomSound();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual void FrameUpdate();
    virtual int Command(unsigned short command, void* data)
    {
        return DispatchEventMessage(this, command, data);
    }
    virtual int OnPlaySound(void*);
    virtual int OnSetDelay(void*);

    Message* m_messages;
    int m_messageCount;
    unsigned int m_ref;
    int m_due;
    char m_soundName[256];
};
#pragma pack(pop)

__declspec(selectany) CGeomSound::Message g_geomSoundMessages[] = {
    {"GeomSound_PlaySound", 0, &CGeomSound::OnPlaySound},
    {"GeomSound_SetDelay", 0, &CGeomSound::OnSetDelay},
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_GeomSound_ClassInfo(
    "ZGEOM_GeomSound", sizeof(CGeomSound), 0, "GeomSound", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CGeomSound>::AllocOne);

CGeomSound::CGeomSound()
{
    REH2_REGISTER_EVENT_MESSAGES(g_geomSoundMessages, 14);
}

CGeomSound::~CGeomSound()
{
    delete[] m_messages;
}

void CGeomSound::Init(ZGEOM*, DBREAD& input)
{
    m_ref = input;
    m_due = -1;
    m_soundName[0] = 0;
}

void CGeomSound::End()
{
}

int CGeomSound::OnPlaySound(void* data)
{
    strcpy(m_soundName, static_cast<char*>(data));
    if (m_due < 0)
        m_due = 0;
    FrameUpdate();
    return 0;
}

int CGeomSound::OnSetDelay(void* data)
{
    m_due = data ? (g_pSysInterface->m_frameTime + TIMETYPE((int)data)).secs >> 10 : 0;
    return 0;
}

void CGeomSound::FrameUpdate()
{
    if (m_due >= 0 && m_due <= (g_pSysInterface->m_frameTime.secs >> 10))
        m_due = -1;
}
