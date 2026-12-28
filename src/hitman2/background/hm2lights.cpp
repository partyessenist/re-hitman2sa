#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\hm2lights.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlight.h"
#include "engine/eventsbase/cuiaction.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath_inline.h"
#include "hitman2/background/buttons_inline.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/z2dobj.h"

#pragma pack(push, 1)
class CLightBase : public CBaseEvent<ZGEOM>
{
public:
    CLightBase();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void InitData();

    static void SetObjectActive(unsigned int ref, bool on)
    {
        ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (on)
            object->MakeActive();
        else
            object->MakeInactive();
    }
    void TurnLightsOnOff(bool);

    REFTAB* m_lights;
    bool m_on;
    unsigned short m_activate;
    unsigned short m_deactivate;
};

class CLightSwitch : public CLightBase
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void SendScriptEvent();

    void Notify()
    {
        if (m_script)
            SendScriptEvent();
        else
        {
            ZGEOM* receiver = g_pSysInterface->m_engine->GeomRefToPtr(m_receiver);
            if (receiver)
                m_geom->SendCommand(receiver, m_message, (void*)m_on);
        }
    }
    void PlaySound();
    void LoadInit();

    unsigned short m_push;
    unsigned short m_message;
    unsigned short m_scriptEvent;
    unsigned int m_wave;
    unsigned int m_receiver;
    char* m_action;
    bool m_script;
};

class CLightBlinking : public CLightBase
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    float m_period;
    TIMETYPE m_next;
    bool m_blinking;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_LightOnOff_ClassInfo(
    "ZGEOM_LightOnOff", sizeof(CLightBase), 0, "LightOnOff", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLightBase>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Lightswitch_ClassInfo(
    "ZGEOM_Lightswitch", sizeof(CLightSwitch), 0, "Lightswitch", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLightSwitch>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_BlinkingLights_ClassInfo(
    "ZGEOM_BlinkingLights", sizeof(CLightBlinking), 0, "BlinkingLights", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLightBlinking>::AllocOne);

CLightBase::CLightBase()
{
    m_lights = 0;
    m_on = true;
}

void CLightBase::Init(ZGEOM*, DBREAD& input)
{
    InitData();
    input.GetRefTab(m_lights);
    m_on = static_cast<unsigned int>(input) != 0;
}

void CLightBase::Init2()
{
    TurnLightsOnOff(m_on);
}

void CLightBase::End()
{
    delete m_lights;
}

int CLightBase::Command(unsigned short message, void*)
{
    if (message == m_activate)
    {
        m_on = true;
        TurnLightsOnOff(true);
    }
    else if (message == m_deactivate)
    {
        m_on = false;
        TurnLightsOnOff(false);
    }
    return 0;
}

void CLightBase::TurnLightsOnOff(bool on)
{
    if (m_lights)
    {
        RefRun it;
        m_lights->RunInitNxtRef(&it);
        for (unsigned int ref = m_lights->RunNxtRef(&it); it._RunPtr; ref = m_lights->RunNxtRef(&it))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!geom)
                continue;
            if (geom->IsDerivedFrom(ZLIGHT::TypeID))
            {
                ZLIGHT* light = static_cast<ZLIGHT*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                // Both targets repeat the lookup for these two subtypes and ignore its result.
                if (geom->IsDerivedFrom(ZGateLightMaster::TypeID))
                    g_pSysInterface->m_engine->GeomRefToPtr(ref);
                else if (geom->IsDerivedFrom(ZGateLightSquareSpotMaster::TypeID))
                    g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (on)
                    light->Enable();
                else
                    light->Disable();
            }
            else if (geom->IsDerivedFrom(Z2DOBJ::TypeID))
                SetObjectActive(ref, on);
            else if (geom->IsDerivedFrom(ZSTDOBJ::TypeID))
                SetObjectActive(ref, on);
        }
    }
}

bool CLightBase::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << *m_lights;
    *game << m_on;
    return true;
}

bool CLightBase::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    InitData();
    *game >> *m_lights;
    *game >> m_on;
    return true;
}

void CLightBase::InitData()
{
    m_lights = new REFTAB(5);
    m_activate = REH2_REGISTER_MESSAGE("ActivateLight", 180);
    m_deactivate = REH2_REGISTER_MESSAGE("DeactivateLight", 181);
}

void CLightBlinking::Init(ZGEOM* geom, DBREAD& input)
{
    CLightBase::Init(geom, input);
    m_period = input;
    m_blinking = m_on;
    if (m_blinking)
        Activate(EventType::FrameUpdate);
    else
        Deactivate(EventType::FrameUpdate, false);
}

void CLightBlinking::Init2()
{
    CLightBase::Init2();
    m_next = TIMETYPE();
}

int CLightBlinking::Command(unsigned short message, void*)
{
    if (message == m_activate)
    {
        m_blinking = true;
        Activate(EventType::FrameUpdate);
    }
    else if (message == m_deactivate)
    {
        m_blinking = false;
        Deactivate(EventType::FrameUpdate, false);
    }
    return 0;
}

void CLightBlinking::FrameUpdate()
{
    if (g_pSysInterface->m_frameTime > m_next)
    {
        m_next = g_pSysInterface->m_frameTime + m_period;
        m_on = !m_on;
        TurnLightsOnOff(m_on);
    }
}

bool CLightBlinking::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    CLightBase::Save(game);
    *game << m_period;
    *game << m_blinking;
    *game << m_next;
    return true;
}

bool CLightBlinking::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    CLightBase::Load(game);
    *game >> m_period;
    *game >> m_blinking;
    *game >> m_next;
    return true;
}

void CLightSwitch::Init(ZGEOM*, DBREAD& input)
{
    InitData();
    m_receiver = input;
    input.GetRefTab(m_lights);
    char* action = input;
    m_message = input;
    m_wave = input;
    m_script = static_cast<int>(input) != 0;
    LoadInit();
    m_action = const_cast<char*>(g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "AllLevels/Actions", action));
}

void CLightSwitch::Init2()
{
    CLightBase::Init2();
    AddCUIAction(m_geom, m_action, m_action, ACTION_TYPE_MESSAGE, m_push,
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 100, 50);
}

int CLightSwitch::Command(unsigned short message, void*)
{
    if (message == m_activate || message == m_deactivate)
    {
        if (message == m_activate)
            m_on = true;
        else if (message == m_deactivate)
            m_on = false;
        TurnLightsOnOff(m_on);
        Notify();
    }
    if (message == m_push)
    {
        m_on = !m_on;
        PlaySound();
        Notify();
        TurnLightsOnOff(m_on);
    }
    return 0;
}

void CLightSwitch::SendScriptEvent()
{
    ZGEOM* receiver = g_pSysInterface->m_engine->GeomRefToPtr(m_receiver);
    m_geom->SendCommand(receiver, m_message, (void*)m_on);
}

void CLightSwitch::PlaySound()
{
    if (m_wave)
        PlayButtonSound(m_geom, m_wave);
}

void CLightSwitch::LoadInit()
{
    m_push = REH2_REGISTER_MESSAGE("PushLightSwitch", 378);
    m_activate = REH2_REGISTER_MESSAGE("ActivateLight", 379);
    m_deactivate = REH2_REGISTER_MESSAGE("DeactivateLight", 380);
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 381);
}

bool CLightSwitch::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    CLightBase::Save(game);
    *game << m_wave;
    *game << m_receiver;
    *game << m_action;
    *game << m_script;
    *game << m_message;
    return true;
}

bool CLightSwitch::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    CLightBase::Load(game);
    *game >> m_wave;
    *game >> m_receiver;
    *game >> &m_action;
    *game >> m_script;
    *game >> m_message;
    LoadInit();
    TurnLightsOnOff(m_on);
    return true;
}
