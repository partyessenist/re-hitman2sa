#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c0_2.cpp"

#include "engine/system/actionmapdefinition.h"

#include "missioncontrol.h"
#include "hitman2/characters/globalval.h"
#include "engine/eventsbase/action.h"
#include "engine/enginedata/resourcecollection.h"

#pragma pack(push, 1)
class CLevelControl02 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual ECharacterType GetCharacterType(REF) const;
    virtual const char* MayNotSave() const;
    virtual void ProceedToNextLevel();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void LoadInit();
    void LoadInit2();
    void ContinueAction();

    unsigned short m_continue;
    REF m_door;
    bool m_proceed;
    bool m_speech22;
    bool m_speech61;
    CAction* m_action;
    REFTAB32 m_weapons;
    REFTAB32 m_ammo;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(02);

SInputActionDefinition ZActionMapActionsLevelControl02[] = {
    {"Proceed", ActionActivation::Tap, "K_P+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {0}
};

REH2_ACTION_MAP(LevelControl02, false)

void CLevelControl02::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_door = ReadMissionInventory(input, m_weapons, m_ammo);
    m_proceed = false;
    m_speech22 = false;
    m_speech61 = false;
    m_loadInventory = true;
    LoadInit();
}

void CLevelControl02::Init2()
{
    CLevelControl::Init2();
    LoadInit2();
}

void CLevelControl02::LoadInit2()
{
    CGlobalCom* global = SetCurrentScene("C0-2", false);
    MYSTR last;
    global->GetVal("strLastCompletedScene", last);
    if (!strcmp(last, "C2-1") || !strcmp(last, "C5-3"))
    {
        if (!strcmp(last, "C2-1"))
            m_speech22 = true;
        else
            m_speech61 = true;
        CAction* action = static_cast<CAction*>(m_geom->FindEvent("Action"));
        if (action)
        {
            m_action = action;
            const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                "/AllLevels/Actions", "CallAgency");
            m_action->ChangeNames(text);
        }
    }
}

void CLevelControl02::FrameUpdate()
{
    if (m_loadInventory)
    {
        REF menu = ReadSceneCom("rINGAMEMENU");
        m_geom->SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_ENABLERESTART", 61), 0);
        LoadInventory(m_weapons, m_ammo, REH2_SOURCE_FILE, 63);
        m_loadInventory = false;
        m_geom->SendCommand(m_door, REH2_REGISTER_MESSAGE("MSG_UNLOCKDOOR", 76), 0);
    }
    else if (m_proceed || g_pSysInterface->m_actions->CheckAction("Proceed", 0))
    {
        ProceedToNextLevel();
        m_proceed = false;
    }
    CLevelControl::FrameUpdate();
}

const char* CLevelControl02::MayNotSave() const
{
    return "AllLevels/Interface/CantSaveNow";
}

void CLevelControl02::ProceedToNextLevel()
{
    REF osd = ReadSceneCom("rOSD");
    int accomplished = 0;
    m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_LASTACCOMPLISHED", 97), &accomplished);
    MYSTR next, name;
    FlushGlobalVal("strPrevScene");
    PushGlobalVal("strPrevScene", "MainMenu");
    {
        MYSTR briefing(GetNextLevel(0)->briefing);
        next = briefing;
    }
    if (strcmp(next, ""))
    {
        g_pSysInterface->m_engine->PopScene();
        g_pSysInterface->m_engine->PushScene(next);
    }
}

inline void CLevelControl02::ContinueAction()
{
    if (m_action)
    {
        const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "/AllLevels/Interface", "Continue");
        m_action->ChangeNames(text);
    }
}

int CLevelControl02::Command(unsigned short command, void* data)
{
    if (command == m_continue)
    {
        if (m_speech22)
        {
            SendScriptEvent("Play22Speech");
            m_speech22 = false;
            ContinueAction();
        }
        else if (m_speech61)
        {
            SendScriptEvent("Play61Speech");
            m_speech61 = false;
            ContinueAction();
        }
        else
            m_proceed = true;
    }
    return CLevelControl::Command(command, data);
}

DEFINE_ENEMY_CHARACTER_TYPE(02)

bool CLevelControl02::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_proceed;
    *save << m_weapons;
    *save << m_ammo;
    *save << m_loadInventory;
    return true;
}

bool CLevelControl02::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_proceed;
    *load >> m_weapons;
    *load >> m_ammo;
    *load >> m_loadInventory;
    LoadInit();
    return true;
}

void CLevelControl02::LoadInit()
{
    m_continue = REH2_REGISTER_MESSAGE("ContinueNextLevel", 172);
    REH2_REGISTER_MESSAGE("MSG_LOADALLINV", 173);
}
