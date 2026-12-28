#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\pointeroptions.cpp"

#include "engine/geomsbase/baseevent.h"
#include "eventmessages.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/ccom.h"
#include <string.h>

// The earlier PointerOption export names CPointerOption.
#pragma pack(push, 1)
class CPointerOption : public CBaseEvent<ZGEOM>
{
public:
    typedef int (CPointerOption::*Handler)(void*);
    struct Message
    {
        const char* name;
        unsigned short id;
        Handler handler;
    };

    CPointerOption();
    virtual ~CPointerOption();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual int Command(unsigned short command, void* data)
    {
        return DispatchEventMessage(this, command, data);
    }
    virtual int OnRequestPointerOptions(void*);
    virtual int OnUsePointerOption(void*);

    Message* m_messages;
    int m_messageCount;
    const char* m_option;
    unsigned int m_first;
    unsigned int m_second;
    unsigned short m_firstMessage;
    unsigned short m_secondMessage;
    int m_once;
    unsigned short m_giveOption;
    bool m_enabled;
};
#pragma pack(pop)

CPointerOption::Message g_pointerOptionMessages[] = {
    {"MSG_RequestPointerOptions", 0, &CPointerOption::OnRequestPointerOptions},
    {"MSG_UsePointerOption", 0, &CPointerOption::OnUsePointerOption},
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_PointerOption_ClassInfo(
    "ZGEOM_PointerOption", sizeof(CPointerOption), 0, "PointerOption", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CPointerOption>::AllocOne);

CPointerOption::CPointerOption()
{
    REH2_REGISTER_EVENT_MESSAGES(g_pointerOptionMessages, 22);
}

CPointerOption::~CPointerOption()
{
    delete[] m_messages;
}

void CPointerOption::Init(ZGEOM*, DBREAD& input)
{
    char* key = input;
    m_option = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", key);
    m_first = input;
    m_firstMessage = input;
    m_second = input;
    m_secondMessage = input;
    m_once = input;
    m_giveOption = REH2_REGISTER_MESSAGE("MSG_GivePointerOption", 40);
    m_enabled = true;
}

void CPointerOption::End()
{
}

int CPointerOption::OnRequestPointerOptions(void*)
{
    if (!m_enabled)
        return 0;
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("CUI", &ref);
    if (!ref)
        return 0;
    ZGEOM* cui = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!cui)
        return 0;
    cui->SendCommand(m_giveOption, const_cast<char*>(m_option), 0);
    return 1;
}

int CPointerOption::OnUsePointerOption(void* data)
{
    char* option = static_cast<CCom*>(data)->GetValPtr("strOption", CCOM_FORMAT_CHAR);
    if (option && !stricmp(option, m_option))
    {
        ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(m_first);
        if (first)
            first->SendCommand(first, m_firstMessage, m_geom);
        ZGEOM* second = g_pSysInterface->m_engine->GeomRefToPtr(m_second);
        if (second)
            second->SendCommand(second, m_secondMessage, m_geom);
        if (m_once)
            m_enabled = false;
    }
    return 1;
}
