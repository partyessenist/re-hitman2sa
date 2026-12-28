#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\button.cpp"

#include "engine/ScriptInterfaces/script_command.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/eventsbase/cuiaction.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_inline.h"
#include "hitman2/background/buttons_inline.h"

#pragma pack(push, 1)
class CButton : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    void SendScriptEvent();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned short m_push;
    unsigned short m_message;
    unsigned short m_scriptEvent;
    unsigned int m_wave;
    unsigned int m_receiver;
    unsigned int m_argument;
    char* m_action;
    float m_value;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Button_ClassInfo(
    "ZGEOM_Button", sizeof(CButton), 0, "Button", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CButton>::AllocOne);

void CButton::Init(ZGEOM*, DBREAD& input)
{
    m_receiver = input;
    char* action = input;
    m_argument = input;
    m_message = input;
    m_value = input;
    m_wave = input;
    m_push = REH2_REGISTER_MESSAGE("PushButton", 46);
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 47);
    m_action = const_cast<char*>(g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", action));
    if (!m_argument)
        m_argument = g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
}

void CButton::Init2()
{
    AddCUIAction(m_geom, m_action, m_action, ACTION_TYPE_MESSAGE, m_push,
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 100, static_cast<int>(m_value));
}

int CButton::Command(unsigned short message, void*)
{
    if (message == m_push)
    {
        ZGEOM* receiver = g_pSysInterface->m_engine->GeomRefToPtr(m_receiver);
        if (receiver)
        {
            m_geom->SendCommand(receiver, m_message, (void*)m_argument);
            if (g_pSysInterface->m_sound && m_wave)
                PlayButtonSound(m_geom, m_wave);
        }
    }
    return 0;
}

inline void CButton::SendScriptEvent()
{
    ScriptCommand<1> event;
    event.name = g_pSysInterface->m_engine->GetZMsgName(m_message);
    event.values[0] = m_argument;
    ZGEOM* receiver = g_pSysInterface->m_engine->GeomRefToPtr(m_receiver);
    m_geom->SendCommand(receiver, m_scriptEvent, &event);
}

bool CButton::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_wave;
    *save << m_receiver;
    *save << m_argument;
    *save << m_action;
    *save << m_value;
    *save << m_message;
    return true;
}

bool CButton::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *load >> m_wave;
    *load >> m_receiver;
    *load >> m_argument;
    *load >> &m_action;
    *load >> m_value;
    *load >> m_message;
    m_push = REH2_REGISTER_MESSAGE("PushButton", 144);
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 145);
    return true;
}
