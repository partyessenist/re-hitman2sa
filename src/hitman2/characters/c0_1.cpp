#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c0_1.cpp"

#include "missioncontrol.h"
#include "engine/drawing/renderbase.h"
#include "engine/eventsbase/action.h"

#pragma pack(push, 1)
class CLevelControl01 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
    virtual void TerminateScene();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    unsigned char m_unknown_0261[6];
    bool m_firstFrame;
    REF m_pickups;
    REFTAB32 m_weapons;
    REFTAB32 m_ammo;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(01);

void CLevelControl01::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_pickups = ReadMissionInventory(input, m_weapons, m_ammo);
    m_firstFrame = true;
}

void CLevelControl01::Init2()
{
    g_pSysInterface->m_currentRender->SetMaxFrameInterval(2);
    AddInitialItems();
    SetCurrentScene("C0-1", true);
    CAction* action = static_cast<CAction*>(m_geom->FindEvent("Action"));
    if (action)
        action->Hide();
}

void CLevelControl01::FrameUpdate()
{
    if (m_firstFrame)
    {
        RefRun first, second;
        HideMissionObjects(&m_weapons, first);
        HideMissionObjects(&m_ammo, second);
        MYSTR highest;
        CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
        if (global->GetVal("strHighestCompletedScene", highest))
        {
            LoadInventory(m_weapons, m_ammo, REH2_SOURCE_FILE, 71);
            g_pSysInterface->m_engine->GeomRefToPtr(m_pickups)->MakeInactive();
        }
        m_firstFrame = false;
    }
    CLevelControl::FrameUpdate();
}

bool CLevelControl01::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_weapons;
    *save << m_ammo;
    *save << m_firstFrame;
    return true;
}

bool CLevelControl01::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_weapons;
    *load >> m_ammo;
    *load >> m_firstFrame;
    return true;
}

void CLevelControl01::MissionCompleted()
{
    REF osd = ReadSceneCom("rOSD");
    m_failed = false;
    MYSTR last("C0-1"), highest;
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    global->SetVal("strLastCompletedScene", "C0-1");
    bool found = global->GetVal("strHighestCompletedScene", highest) != 0;
    if (!found || !stricmp("C0-1", highest))
    {
        global->SetVal("strHighestCompletedScene", last);
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_FIRSTSAVEINV", 134), 0);
    }
    else
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_SAVECURRENTINV", 137), 0);
    REF stats = ReadSceneCom("rSTATISTICS");
    m_geom->SendCommand(stats, REH2_REGISTER_MESSAGE("MSG_STORESTATS", 141), 0);
    TerminateScene();
}

void CLevelControl01::TerminateScene()
{
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR cutscene("C1-1\\C1-1_CUT_MissionBriefing");
    MYSTR next("C1-1\\C1-1__LOAD");
    g_pSysInterface->m_engine->PopScene();
    global->SetVal("strNextScene", next);
    g_pSysInterface->m_engine->PushScene(cutscene);
}

int CLevelControl01::Command(unsigned short command, void* data)
{
    ZHITMAN2* player = GetPlayer();
    REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 166);
    if (command == REH2_REGISTER_MESSAGE("GiveWeapon", 167))
        AddItem("GunHardballer_PICKUP");
    else if (command == REH2_REGISTER_MESSAGE("SetSkin", 173))
        SetSkin(player, reinterpret_cast<REF>(data));
    else if (command == REH2_REGISTER_MESSAGE("TriggerLevelEnd", 180))
    {
        CAction* action = static_cast<CAction*>(m_geom->FindEvent("Action"));
        if (action)
            action->Show();
    }
    else if (command == REH2_REGISTER_MESSAGE("ContinueNextLevel", 191))
        MissionCompleted();
    return CLevelControl::Command(command, data);
}

DEFINE_ENEMY_CHARACTER_TYPE(01)
