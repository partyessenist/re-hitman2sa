#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\levelcontrol.cpp"

#include "engine/audio/audio.h"
#include "engine/zstdlib/zstring.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/enginedata/sceneobject_inline.h"
#include "missioncontrol.h"
#include "engine/system/progressbar_inline.h"
#include "hitman2/characters/zhitman2_inline.h"
#include "hitman2/characters/globalval.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/ScriptInterfaces/script_command.h"
#include "hitman2/gui/ingamemap.h"
#include "hitman2/gui/saveinv.h"
#include "engine/drawing/renderbase.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/actorsearch.h"
#include "engine/zstdlib/reftab.h"
#include "engine/geomsextend/itemgroups_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/system/module_debug.h"
#include "hitman2/characters/inventoryammo_inline.h"

const char* g_szTrackLinkObjects = "TrackLinkObjects";

SInputActionDefinition ZActionMapActionsLevelControl[] = {
    {"Die", ActionActivation::Tap, "K_J+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"CompleteLevel", ActionActivation::Tap, "K_C+K_LSHIFT", "0", 0, 0, ActionOption::DebugKey},
    {"Menu", ActionActivation::Tap, "K_ESCAPE", "0", 0, 0, 0},
    {"Briefing", ActionActivation::Tap, "K_B", "0", 0, 0, 0},
    {"Map", ActionActivation::Tap, "K_M", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(LevelControl, false)

ZActionMapDefinition** GetLevelCtrlActionMaps()
{
    static ZActionMapDefinition* aMaps[] = { &ZActionMapLevelControlInstance, 0 };
    return aMaps;
}

const CLevelControl::NextLevel CLevelControl::s_asNextLevel[] = {
    { "C0-1", "C1-1\\C1-1_Cut_MissionBriefing", "C1-1\\C1-1__MAIN" },
    { "C1-1", "C2-1\\C2-1_Briefing", "C2-1\\C2-1__MAIN" },
    { "C2-1", "C2-2\\C2-2_Briefing", "C2-2\\C2-2__MAIN" },
    { "C2-2", "C2-3\\C2-3_Briefing", "C2-3\\C2-3__MAIN" },
    { "C2-3", "C2-4\\C2-4_Briefing", "C2-4\\C2-4__MAIN" },
    { "C2-4", "C3-1\\C3-1_Briefing", "C3-1\\C3-1__MAIN" },
    { "C3-1", "C3-2a\\C3-2a_Briefing", "C3-2a\\C3-2a__MAIN" },
    { "C3-2a", "C3-2b\\C3-2b_Briefing", "C3-2b\\C3-2b__MAIN" },
    { "C3-2b", "C3-3\\C3-3_Briefing", "C3-3\\C3-3__MAIN" },
    { "C3-3", "C4-1\\C4-1_Briefing", "C4-1\\C4-1__MAIN" },
    { "C4-1", "C4-2\\C4-2_CUT_MissionBriefing", "C4-2\\C4-2__MAIN" },
    { "C4-2", "C4-3\\C4-3__LOAD", "C4-3\\C4-3__MAIN" },
    { "C4-3", "C5-1\\C5-1_Briefing", "C5-1\\C5-1__MAIN" },
    { "C5-1", "C5-2\\C5-2_Briefing", "C5-2\\C5-2__MAIN" },
    { "C5-2", "C5-3\\C5-3_Briefing", "C5-3\\C5-3__MAIN" },
    { "C5-3", "C6-1\\C6-1_Briefing", "C6-1\\C6-1__MAIN" },
    { "C6-1", "C6-2\\C6-2_Briefing", "C6-2\\C6-2__MAIN" },
    { "C6-2", "C6-3\\C6-3_Briefing", "C6-3\\C6-3__MAIN" },
    { "C6-3", "C7-1\\C7-1_Briefing", "C7-1\\C7-1__MAIN" },
    { "C7-1", "C8-1\\C8-1__LOAD", "C8-1\\C8-1__MAIN" },
    { "C8-1", "AllLevels\\LevelMenu", "" },
    { "C8-1", "", "" }
};

// The last row supplies the title after C8-1 and is never searched.
inline unsigned int CLevelControl::FindLevelIndex(const char* scene)
{
    unsigned int i;
    for (i = 0; i < sizeof(s_asNextLevel) / sizeof(s_asNextLevel[0]) - 1; ++i)
        if (!strcmp(scene, s_asNextLevel[i].scene))
            break;
    return i;
}

const CLevelControl::NextLevel* __fastcall CLevelControl::GetNextLevel(const char* scene)
{
    if (!scene)
    {
        // Both targets destroy the local string before searching the table.
        MYSTR last;
        scene = last;
        g_pSysInterface->m_engine->GetGlobalCom()->GetVal("strLastCompletedScene", last);
    }
    unsigned int i = FindLevelIndex(scene);
    return &s_asNextLevel[i];
}

const CLevelControl::NextLevel* __fastcall CLevelControl::GetNextLevelName(const char* scene)
{
    unsigned int i = FindLevelIndex(scene);
    return &s_asNextLevel[i + 1];
}

CLevelControl::CLevelControl()
    : m_timedFunctions(4, 1), m_harmed(32)
{
    m_collectiveAnger = 0;
    m_menu = false;
    m_briefing = false;
    SetSceneObjectRef("LevelControlCode", this);
    m_nextScene = "C0-2\\C0-2__MAIN";
    m_headshots = 0;
    m_enemiesHarmed = 0;
    m_enemiesKilled = 0;
    m_innocentsHarmed = 0;
    m_innocentsKilled = 0;
    m_closeEncounters = 0;
    m_alerts = 0;
    m_nextAlert = TIMETYPE();
    m_mapMode = false;
    m_showingStats = false;
    m_inventory = false;
    m_failed = false;
}

void CLevelControl::LoadInit()
{
    SetSceneGeomRef("LevelControl", m_geom, CCOM_TYPE_REF);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapLevelControlInstance, "LevelControl", 0);
    m_msgCharacterKilled = REH2_REGISTER_MESSAGE("CharacterKilled", 142);
    m_msgCharacterHarmed = REH2_REGISTER_MESSAGE("CharacterHarmed", 143);
    m_msgMissionFailed = REH2_REGISTER_MESSAGE("MissionFailed", 144);
    m_msgMissionCompleted = REH2_REGISTER_MESSAGE("MissionCompleted", 145);
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 146);
    m_msgBriefingMenuOpened = REH2_REGISTER_MESSAGE("BriefingMenuOpened", 147);
    m_msgIngameMenuOpened = REH2_REGISTER_MESSAGE("IngameMenuOpened", 148);
    m_msgIngameMapOpened = REH2_REGISTER_MESSAGE("IngameMapOpened", 149);
    m_msgStatDone = REH2_REGISTER_MESSAGE("MSG_STATDONE", 150);
    m_msgRestartLevel = REH2_REGISTER_MESSAGE("RestartLevel", 151);
    m_msgToggleBriefing = REH2_REGISTER_MESSAGE("ToggleBriefing", 152);
    m_msgToggleMap = REH2_REGISTER_MESSAGE("ToggleMap", 153);
    m_msgIngameInventoryOpened = REH2_REGISTER_MESSAGE("IngameInventoryOpened", 154);
    m_msgUseItem = REH2_REGISTER_MESSAGE("levelcontrolnotifyuseitem", 155);
    m_msgPickupItem = REH2_REGISTER_MESSAGE("levelcontrolnotifypickupitem", 156);
    m_msgChangeClothes = REH2_REGISTER_MESSAGE("levelcontrolnotifychangeclothes", 157);
    m_msgSetLoadSaveMenuCancelEnabled = REH2_REGISTER_MESSAGE("SetLoadSaveMenuCancelEnabled", 158);
    m_stealth = 0.0f;
    m_aggression = 0.0f;
    m_loadInventory = true;
    m_lastToggle = TIMETYPE();
    m_menuEnabled = true;
    m_actionMenu = g_pSysInterface->m_actions->GetActionID("Menu");
    m_actionBriefing = g_pSysInterface->m_actions->GetActionID("Briefing");
    m_actionMap = g_pSysInterface->m_actions->GetActionID("Map");
    m_actionCompleteLevel = g_pSysInterface->m_actions->GetActionID("CompleteLevel");
}

void CLevelControl::Init(ZBoxPrimitive*, DBREAD& input)
{
    input.GetRefTab(&m_initialItems);
    m_player = ReadSceneCom("HitmanGround");
    m_saveGames = 3;
    m_savesUsed = 0;
    Difficulty::SetSaveLimit(m_saveGames);
    LoadInit();
    g_pSysInterface->m_currentRender->SetMaxFrameInterval(2);
    FlushGlobalVal("strPrevScene");
    PushGlobalVal("strPrevScene", "MainMenu");
}

void CLevelControl::Init2()
{
    AddInitialItems();
    AddItem("LockPick");
    AddItem("CloseCombatFiberWire");
    AddItem("Binoculars");
}

void CLevelControl::End()
{
    g_pSysInterface->m_timeMultiplier = 1.0f;
    g_pSysInterface->m_engine->GetSceneCom()->RemoveVal("LevelControl", 0);
    g_pSysInterface->m_actions->RemoveActionMap("LevelControl");
}

int CLevelControl::Command(unsigned short msg, void* data)
{
    if (msg == m_msgCharacterKilled)
    {
        REF ref = *static_cast<REF*>(data);
        ECharacterType type = GetCharacterType(ref);
        CharacterKilled(ref, type);
    }
    else if (msg == m_msgMissionFailed)
        MissionFailed();
    else if (msg == m_msgMissionCompleted)
        MissionCompleted();
    else if (msg == m_msgCharacterHarmed)
    {
        REF ref = *static_cast<REF*>(data);
        ECharacterType type = GetCharacterType(ref);
        CharacterHarmed(ref, type);
    }
    else if (msg == m_msgIngameMenuOpened)
    {
        m_menu = data != 0;
        if (!m_menu)
        {
            m_lastToggle = g_pSysInterface->m_frameTime;
            unsigned int menu = ReadSceneCom("rINGAMEMENU");
            m_geom->SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_SHOWINGAMEMENU", 252),
                (void*)m_menu);
        }
    }
    else if (msg == m_msgIngameMapOpened)
    {
        bool open = data != 0;
        m_mapMode = open;
        GetPlayer()->m_mapMode = open;
        if (!m_mapMode)
            m_lastToggle = g_pSysInterface->m_frameTime;
    }
    else if (msg == m_msgBriefingMenuOpened)
    {
        m_briefing = data != 0;
        if (!m_briefing)
            m_lastToggle = g_pSysInterface->m_frameTime;
    }
    else if (msg == m_msgIngameInventoryOpened)
        m_inventory = data != 0;
    else if (msg == m_msgStatDone)
    {
        g_pSysInterface->m_engine->PauseScene(false);
        TerminateScene();
    }
    else if (msg == m_msgRestartLevel)
        RestartLevelCleanup();
    else if (msg == m_msgToggleBriefing)
        ToggleBriefing();
    else if (msg == m_msgToggleMap)
        ToggleMap((int)data);
    else if (msg == m_msgPickupItem)
        OnHitmanPickupItem(static_cast<ZItem*>(data));
    else if (msg == m_msgUseItem)
        OnHitmanUseItem(static_cast<ZItem*>(data));
    else if (msg == m_msgChangeClothes)
        OnHitmanChangeClothes(static_cast<const char*>(data));
    else if (msg == m_msgSetLoadSaveMenuCancelEnabled)
        m_menuEnabled = data != 0;
    return 0;
}

void CLevelControl::PushPopScene(bool push)
{
    if (push)
        OnPushScene();
    else
        OnPopScene();
}

bool CLevelControl::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    --m_saveGames;
    ++m_savesUsed;
    *save << m_nextScene;
    *save << m_headshots;
    *save << m_enemiesHarmed;
    *save << m_enemiesKilled;
    *save << m_innocentsHarmed;
    *save << m_innocentsKilled;
    *save << m_alerts;
    *save << m_stealth;
    *save << m_aggression;
    *save << m_player;
    *save << m_lastToggle;
    *save << m_loadInventory;
    *save << m_failed;
    *save << m_menu;
    *save << m_mapMode;
    *save << m_briefing;
    *save << m_showingStats;
    *save << m_closeEncounters;
    *save << m_inventory;
    *save << m_saveGames;
    *save << m_savesUsed;

    SBinTreeNode* current = m_harmed.GetTopNode();
    unsigned int count = 0;
    for (; current; current = m_harmed.Next(current))
        ++count;
    *save << count;
    SBinTreeNode* node;
    for (node = m_harmed.GetTopNode(); node; node = m_harmed.Next(node))
    {
        *save << node->m_lKey;
        *save << static_cast<SValNode*>(node)->m_lVal;
    }

    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR value;
    global->GetVal("strLastCompletedScene", value);
    *save << value;
    global->GetVal("strHighestCompletedScene", value);
    *save << value;
    global->GetVal("strCurrentScene", value);
    *save << value;
    *save << (int)CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
    return true;
}

bool CLevelControl::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    LoadInit();
    *load >> m_nextScene;
    *load >> m_headshots;
    *load >> m_enemiesHarmed;
    *load >> m_enemiesKilled;
    *load >> m_innocentsHarmed;
    *load >> m_innocentsKilled;
    *load >> m_alerts;
    *load >> m_stealth;
    *load >> m_aggression;
    *load >> m_player;
    *load >> m_lastToggle;
    *load >> m_loadInventory;
    *load >> m_failed;
    *load >> m_menu;
    *load >> m_mapMode;
    *load >> m_briefing;
    *load >> m_showingStats;
    *load >> m_closeEncounters;
    *load >> m_inventory;
    *load >> m_saveGames;
    *load >> m_savesUsed;

    unsigned int count;
    *load >> count;
    for (unsigned int i = 0; i < count; ++i)
    {
        unsigned int key, entry;
        *load >> key;
        *load >> entry;
        m_harmed.InsertKey(key, entry);
    }

    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR value;
    *load >> value;
    global->SetVal("strLastCompletedScene", value);
    *load >> value;
    if (value.Length())
        global->SetVal("strHighestCompletedScene", value);
    else
        global->RemoveVal("strHighestCompletedScene", 0);
    *load >> value;
    global->SetVal("strCurrentScene", value);
    int difficulty;
    *load >> difficulty;
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal("lethed", difficulty);
    g_pSysInterface->m_currentRender->SetMaxFrameInterval(2);
    return true;
}

void CLevelControl::FrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction(m_actionMenu, 0))
        ToggleMenu();
    if (g_pSysInterface->m_actions->CheckAction(m_actionBriefing, 0))
        ToggleBriefing();
    if (g_pSysInterface->m_actions->CheckAction(m_actionMap, 0))
        ToggleMap(0);
    if (g_pSysInterface->m_engine->IsPaused())
        return;

    int anger = GetCollectiveAnger();
    unsigned int meter = ReadSceneCom("rStressMeter");
    m_geom->SendCommand(meter, REH2_REGISTER_MESSAGE("MSG_STRESSSETVAL", 479), &anger);

    static long m_lCurrentLevel = 0;
    int music = anger > 50 ? 50 : 0;
    if (music != m_lCurrentLevel)
    {
        m_lCurrentLevel = music;
        m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("MusicChange", 493), (void*)music);
    }
    if (m_loadInventory)
    {
        unsigned short message = REH2_REGISTER_MESSAGE("MSG_LOADSELECTEDINV", 501);
        unsigned int osd = ReadSceneCom("rOSD");
        m_geom->SendCommand(osd, message, 0);
        SetDefaultProgressBarRect();
        m_loadInventory = false;
    }
    if (g_pSysInterface->m_actions->CheckAction("Die", 0))
        MissionFailed();
    if (g_pSysInterface->m_actions->CheckAction(m_actionCompleteLevel, 0)
            && !stristr(g_pSysInterface->m_engine->GetSceneName(), "C0-2"))
        MissionCompleted();

    TIMETYPE now = g_pSysInterface->m_frameTime;
    LINKSORTREFTAB* functions = &m_timedFunctions;
    if (functions)
    {
        RefRun it;
        functions->RunInitNxtRef(&it);
        TimedFunction* entry;
        while ((entry = reinterpret_cast<TimedFunction*>(functions->RunNxtRefPtr(&it))) != 0)
        {
            if (entry->time.secs <= now.secs)
            {
                LevelFunction function = entry->function;
                (this->*function)();
                functions->RunDelRef(&it);
            }
        }
    }
}

void CLevelControl::OnPushScene()
{
}

void CLevelControl::OnPopScene()
{
}

static inline void RemoveHarm(ZValTree& harmed, REF ref, unsigned int& count)
{
    if (harmed.Search(ref))
    {
        --count;
        harmed.DeleteKey(ref);
    }
}

static inline void RecordHarm(ZValTree& harmed, REF ref, unsigned int& count)
{
    if (!harmed.Search(ref))
    {
        ++count;
        harmed.InsertKey(ref, 0);
    }
}

void CLevelControl::CharacterKilled(REF ref, ECharacterType type)
{
    if (type == Innocent)
    {
        ++m_innocentsKilled;
        AddAggression(3.0f);
        RemoveHarm(m_harmed, ref, m_innocentsHarmed);
    }
    else if (type == Enemy)
    {
        ++m_enemiesKilled;
        AddAggression(2.0f);
        RemoveHarm(m_harmed, ref, m_enemiesHarmed);
    }
    m_geom->SendCommand(m_geom,
        REH2_REGISTER_MESSAGE("ScriptCharacterKilled", 572),
        reinterpret_cast<void*>(ref));
}

void CLevelControl::CharacterHarmed(REF ref, ECharacterType type)
{
    if (type == Innocent)
    {
        AddAggression(3.0f);
        RecordHarm(m_harmed, ref, m_innocentsHarmed);
    }
    else if (type == Enemy)
    {
        AddAggression(1.0f);
        RecordHarm(m_harmed, ref, m_enemiesHarmed);
    }
}

REF CLevelControl::FindActor(const char* name)
{
    ZLIST* list = FindNamedList(g_szTrackLinkObjects);
    REF ref;
    if (FindNamedActor(list, name, ref))
        return ref;
    return 0;
}

void CLevelControl::AddAggression(float value)
{
    m_aggression += value;
}

// SLUS 0x174940 and earlier Windows 0x54db50. No retail body survives.
inline void CLevelControl::AddStealth(float value)
{
    m_stealth += value;
}

void CLevelControl::MissionFailed()
{
    if (m_mapMode)
        ToggleMap(0);
    m_failed = true;
    ZGEOM* osd = g_pSysInterface->m_engine->GeomRefToPtr(
        ReadSceneCom("rOSD"));
    osd->SendCommand(REH2_REGISTER_MESSAGE("MSG_MISSIONFAILED", 631), 0, 0);
    unsigned int menu = ReadSceneCom("rINGAMEMENU");
    m_geom->SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_ENABLECONTINUE", 634), 0);
    AddTimedFunction(1.0f, &CLevelControl::ForceToggleMenu);
}

void CLevelControl::MissionCompleted()
{
    if (m_failed)
        return;
    if (m_mapMode)
        ToggleMap(0);
    unsigned int osd = ReadSceneCom("rOSD");
    MYSTR last, highest;
    m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_SAVECURRENTINV", 667), 0);
    m_failed = false;
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    global->GetVal("strNextScene", m_nextScene);
    global->GetVal("strLastCompletedScene", last);
    bool found = global->GetVal("strHighestCompletedScene", highest) != 0;
    if (!found || stricmp(last, highest) > 0)
        global->SetVal("strHighestCompletedScene", last);

    ZHITMAN2* player = GetPlayer();
    sStatStruct stats;
    strcpy(stats.scene, last);
    stats.shotsFired = player->GetShotsFired();
    stats.closeEncounters = m_closeEncounters + player->GetCloseEncounters();
    stats.headshots = m_headshots;
    stats.alerts = m_alerts;
    stats.enemiesKilled = m_enemiesKilled;
    stats.enemiesHarmed = m_enemiesHarmed;
    stats.innocentsKilled = m_innocentsKilled;
    stats.innocentsHarmed = m_innocentsHarmed;
    TIMETYPE time = g_pSysInterface->m_frameTime;
    stats.seconds = time.secs >> 10;
    stats.savesUsed = m_savesUsed;
    unsigned int statistics = ReadSceneCom("rSTATISTICS");
    if (strcmp(last, "C8-1"))
    {
        m_showingStats = true;
        m_geom->SendCommand(statistics, REH2_REGISTER_MESSAGE("MSG_SHOWSTATS", 696), &stats);
    }
    else
    {
        m_geom->SendCommand(statistics, REH2_REGISTER_MESSAGE("MSG_STORESTATS", 700), 0);
        TerminateScene();
    }
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->DeleteSounds(SoundGroup::Effects);
}

void CLevelControl::TerminateScene()
{
    if (!IsRunningFromIntro())
        return;
    if (m_failed)
    {
        unsigned int menu = ReadSceneCom("rINGAMEMENU");
        m_geom->SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_ENABLECONTINUE", 737), 0);
        ToggleMenu();
    }
    else
    {
        BlankScreen();
        g_pSysInterface->m_engine->PopScene();
        g_pSysInterface->m_engine->PushScene(m_nextScene);
    }
}

bool CLevelControl::IsRunningFromIntro() const
{
    return true;
}

void CLevelControl::AddTimedFunction(float delay, LevelFunction function)
{
    TIMETYPE time = g_pSysInterface->m_frameTime + delay;
    REF* payload = m_timedFunctions.AddSort(0, time.secs * (1.0f / 1024.0f), 0);
    // AddSort returns the payload immediately after the reference word.
    TimedFunction* entry = reinterpret_cast<TimedFunction*>(payload - 1);
    entry->function = function;
    entry->time = time;
}

void CLevelControl::ForceToggleMenu()
{
    if (m_briefing)
        ToggleBriefing();
    if (m_mapMode)
        ToggleMap(1);
    ToggleMenu();
}

void CLevelControl::ToggleMenu()
{
    if (!m_menu && m_lastToggle.secs > g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(0.2f).secs)
        return;
    if (m_briefing || m_mapMode || m_showingStats || m_inventory || !m_menuEnabled)
        return;
    unsigned int menu = ReadSceneCom("rINGAMEMENU");
    m_geom->SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_SHOWINGAMEMENU", 794),
        reinterpret_cast<void*>(!m_menu));
}

void CLevelControl::ToggleBriefing()
{
    if (!m_briefing && m_lastToggle.secs > g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(0.2f).secs)
        return;
    if (m_menu || m_mapMode || m_showingStats || m_inventory ||
        g_pSysInterface->m_currentRender->m_cutSequenceCount || m_failed)
        return;
    unsigned int menu = ReadSceneCom("rBRIEFINGMENU");
    m_geom->SendCommand(menu, REH2_REGISTER_MESSAGE("MSG_SHOWBRIEFINGMENU", 804),
        reinterpret_cast<void*>(!m_briefing));
}

void CLevelControl::ToggleMap(int mode)
{
    if (m_menu || m_briefing || m_showingStats || m_failed || m_inventory)
        return;
    CIngameMap* map = GetIngameMap();
    if (map)
    {
        if (m_mapMode && mode != 1)
            map->CloseMap();
        else if (!g_pSysInterface->m_engine->IsPaused() && mode != -1)
            map->OpenMap();
    }
}

void CLevelControl::HitmanDied()
{
    unsigned int osd = ReadSceneCom("rOSD");
    m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_WEAPONSDISPLAYSHOW", 835), 0);
    m_geom->SendCommand(REH2_REGISTER_MESSAGE("HITMAN_DEAD", 836), 0, 0);
}

void CLevelControl::HitmanChangedClothes()
{
    m_geom->SendCommand(REH2_REGISTER_MESSAGE("Hitman_ChangedClothes", 843), 0, 0);
}

void CLevelControl::SetActorAnger(unsigned int, int anger)
{
    if (anger > m_collectiveAnger)
        m_collectiveAnger = anger;
}

int CLevelControl::GetCollectiveAnger()
{
    if (m_collectiveAnger > 0)
        --m_collectiveAnger;
    return m_collectiveAnger;
}

void CLevelControl::IncHeadshots()
{
    ++m_headshots;
}

void CLevelControl::IncAlerts()
{
    ++m_alerts;
}

void CLevelControl::IncAlerts(float delay)
{
    if (m_nextAlert.secs - g_pSysInterface->m_actTime.secs < 0)
    {
        m_nextAlert = g_pSysInterface->m_actTime + delay;
        ++m_alerts;
    }
}

void CLevelControl::IncCloseEncounters()
{
    ++m_closeEncounters;
}

const char* CLevelControl::MayNotSave() const
{
    ZHITMAN2* player = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_player));
    if (m_failed)
        return "AllLevels/Interface/CantSaveNow";
    if (player->IsDead())
        return "AllLevels/Interface/CantSaveNow";
    if (!player->MaySave())
        return "AllLevels/Interface/CantSaveNow";
    if (m_timedFunctions.Count())
        return "AllLevels/Interface/CantSaveNow";
    if ((int)ReadSceneCom("HitmanDisabled"))
        return "AllLevels/Interface/CantSaveNow";
    if (m_saveGames <= 0)
        return "AllLevels/Interface/NoMoreSaves";
    return 0;
}

unsigned int CLevelControl::AddItem(unsigned int ref)
{
    return AddItem(ref, 0);
}

unsigned int CLevelControl::AddItem(const char* name)
{
    return AddItem(0, name);
}

static inline unsigned short AddToInventoryMessage(int line)
{
    return REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", line);
}

unsigned int CLevelControl::AddItem(unsigned int ref, const char* name)
{
    unsigned short addItem = AddToInventoryMessage(934);
    unsigned int result = ref;
    ZGROUP* group = WeaponsGroup();
    for (int i = 0; i < 2; ++i)
    {
        if (!group)
            break;
        ZGEOM* item;
        if (name)
        {
            item = group->FindGeom(name, 0);
            ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
        }
        else
            item = group->FindGeom(objectName(g_pSysInterface->m_engine->GeomRefToPtr(ref)), 0);

        if (item)
        {
            if (item->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
            {
                unsigned int existing = IsInInventory(objectName(item));
                if (!existing)
                {
                    m_geom->SendCommand(m_player, addItem, (void*)ref);
                    existing = IsInInventory(objectName(item));
                    if (static_cast<ZItemTemplateWeapon*>(item)->CanHaveMagazines())
                        AddAmmoFor(static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(existing)));
                }
                return existing;
            }
            else if (item->IsDerivedFrom(ZItemTemplateAmmo::TypeID))
                result = AddAmmo(static_cast<ZItemTemplateAmmo*>(item));
            else
            {
                m_geom->SendCommand(m_player, addItem, (void*)ref);
                result = IsInInventory(objectName(item));
            }
            break;
        }
        group = ItemsGroup();
    }
    return result;
}

inline void CLevelControl::GiveProjectiles(ZHITMAN2* player, ZItemWeapon* weapon, ZItemAmmo* item)
{
    item->AddNrProjectiles(NumBulletsToAdd(weapon));
    player->InvalidateAmmoCount();
}

// A newly created stack can merge into another inventory entry.
static inline ZItemAmmo* FindInventoryAmmo(CLevelControl* level, ZItemTemplateAmmo* ammo, REF& ref)
{
    ref = level->IsInInventory(objectName(ammo));
    return static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

unsigned int CLevelControl::AddAmmoFor(ZItemWeapon* weapon)
{
    ZItemTemplateAmmo* ammo = weapon->GetAmmoTemplate();
    ZHITMAN2* player = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_player));
    REF ref;
    ZItemAmmo* item = FindInventoryAmmo(this, ammo, ref);
    if (!item)
    {
        ZGROUP* weapons = WeaponsGroup();
        if (weapons)
        {
            ZGEOM* source = weapons->FindGeom(objectName(ammo), 0);
            if (source)
            {
                ref = g_pSysInterface->m_engine->GeomPtrToRef(source);
                if (ref)
                {
                    unsigned short message = AddToInventoryMessage(1009);
                    m_geom->SendCommand(m_player, message, (void*)ref);
                    item = FindInventoryAmmo(this, ammo, ref);
                    if (item)
                    {
                        GiveProjectiles(player, weapon, item);
                    }
                    else
                        ModuleDebugBreak();
                }
            }
        }
    }
    else
    {
        GiveProjectiles(player, weapon, item);
    }
    return ref;
}

unsigned int CLevelControl::AddAmmo(ZItemTemplateAmmo* ammo)
{
    unsigned int ref = IsInInventory(objectName(ammo));
    if (ref)
        return ref;
    ZGROUP* weapons = WeaponsGroup();
    if (!weapons)
        return 0;
    ZGEOM* source = weapons->FindGeom(objectName(ammo), 0);
    if (!source)
        return 0;
    ref = g_pSysInterface->m_engine->GeomPtrToRef(source);
    if (!ref)
        return 0;
    unsigned short message = AddToInventoryMessage(1050);
    m_geom->SendCommand(m_player, message, (void*)ref);
    ZItemAmmo* item = FindInventoryAmmo(this, ammo, ref);
    if (item)
    {
        item->AddNrProjectiles(item->GetNrProjectiles());
        return ref;
    }
    ModuleDebugBreak();
    return 0;
}

int CLevelControl::NumBulletsToAdd(ZItemWeapon* weapon)
{
    const char* name = objectName(weapon);
    weapon->GetAmmoTemplate();
    return InventoryAmmo::Count(name, weapon->GetProjectilesPerMagazine(), InventoryAmmo::LevelControl);
}

unsigned int CLevelControl::IsInInventory(const char* name)
{
    REFTAB32 items;
    m_geom->SendCommand(m_player, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 1097), &items);
    RefRun it;
    REH2_FOR_EACH_REF(&items, it, ref)
    {
        ZItem* item = REH2_RESOLVE_ITEM(ref);
        if (!strcmp(name, objectName(item->GetItemTemplate())))
            return ref;
    }
    return 0;
}

void CLevelControl::SendCommandToLevelControl(void* data)
{
    m_geom->SendCommand(m_geom, m_scriptEvent, data);
}

void CLevelControl::SendScriptEvent(char* name)
{
    char* event = name;
    m_geom->SendCommand(m_geom, m_scriptEvent, &event);
}

void CLevelControl::SendScriptEvent_r(char* name, unsigned int ref)
{
    ScriptCommand<1> event;
    event.name = name;
    event.values[0] = ref;
    m_geom->SendCommand(m_geom, m_scriptEvent, &event);
}

void CLevelControl::RestartLevelCleanup()
{
    BlankScreen();
    if (g_pSysInterface->m_currentRender->m_cutSequenceCount)
        g_pSysInterface->m_currentRender->SetInCutSequence(false);
    unsigned int osd = ReadSceneCom("rOSD");
    bool restart = true;
    m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_SAVECURRENTINV", 1159), &restart);
}

void CLevelControl::BlankScreen()
{
    unsigned int camera = ReadSceneCom("BlackScreenCamera_OverrideBackCol");
    union { float value; void* data; } quality;
    quality.value = 10000.0f;
    m_geom->SendCommand(camera, REH2_REGISTER_MESSAGE("SetQuality", 1166),
        quality.data);
}

void CLevelControl::AddSaveGame()
{
    ++m_saveGames;
}

void __fastcall PushGlobalVal(const char* name, const char* value)
{
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    char key[256];
    int i = 0;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s", name);
    while (global->Exists(key, 0))
        g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", name, ++i);
    while (i)
    {
        MYSTR next(key);
        if (--i)
            g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", name, i);
        else
            g_pSysInterface->BeforeFormat()->SPrintF(key, "%s", name);
        MYSTR current(global->GetVal(key));
        global->SetVal(next, current);
    }
    global->SetVal(name, value);
}

MYSTR __fastcall PopGlobalVal(const char* name)
{
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    MYSTR result(global->GetVal(name));
    (char*)result; // The conversion also occurs on SLUS before removing the key.
    global->RemoveVal(name, 0);
    MYSTR previous(name);
    char key[256];
    int i = 1;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", name, i);
    while (global->Exists(key, 0))
    {
        MYSTR current(global->GetVal(key));
        global->RemoveVal(key, 0);
        global->SetVal(previous, current);
        ++i;
        previous = key;
        g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", name, i);
    }
    return result;
}

void __fastcall FlushGlobalVal(const char* name)
{
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    char key[256];
    int i = 0;
    g_pSysInterface->BeforeFormat()->SPrintF(key, "%s", name);
    while (global->Exists(key, 0))
    {
        global->RemoveVal(key, 0);
        g_pSysInterface->BeforeFormat()->SPrintF(key, "%s%d", name, ++i);
    }
}
