#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\statisticsscreen.cpp"

#include "engine/zwindows/winsys.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/gui/menu_osd_inline.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "hitman2/gui/MainMenu.h"
#include "hitman2/gui/saveinv.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/system/actions.h"
#include "engine/geomsbase/zcamera.h"
#include "hitman2/gui/menu_window_inline.h"
#include "hitman2/gui/menu_position_inline.h"
#include "hitman2/gui/menu_scene_inline.h"
#include "hitman2/gui/interface_text_inline.h"
#include "engine/audio/audio.h"
#include <math.h>
#include <string.h>

#pragma pack(push, 1)
class CStatisticsScreen : public CMenuWindow
{
public:
    void ReadInputs(DBREAD&);
    void SetupGrids();
    virtual void Init(ZWINDOW*, DBREAD&);
    virtual void Init2();
    virtual void Show(bool);
    virtual void LoadInit();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool OnCommand(unsigned int);
    virtual bool OnKeyDown(unsigned int);
    void PopAll();
    void HideAll(bool);
    void ShowValues(sStatStruct);
    virtual bool OnWindowOpen(unsigned int, bool);
    virtual bool OnWindowClose(unsigned int, bool);

    REF m_returnWindow;
    REF m_stealthBar;
    REF m_aggressionBar;
    REF m_rating;
    REF m_timeUsed;
    REF m_texts;
    REF m_exitWindow; // null on Windows, SaveMenu on PS2
    unsigned int m_stealth;
    unsigned int m_aggression;
    const char* m_bonusWeapon;
    bool m_confirm;
    bool m_level;
    int m_grid[8][8];
    static const char* s_asRatings[];
    static sStatStruct m_Stats;
};

class CStatisticsLevel : public CStatisticsScreen
{
public:
    virtual void Init2();
    // The Windows slot is empty. The PS2 override calls LoadInit.
    virtual void Load2();
    virtual void LoadInit();
    virtual int Command(unsigned short, void*);
    void StoreValues(bool);
    virtual void Show(bool);
    virtual bool OnWindowOpen(unsigned int, bool);
    void CalculateAward(sStatStruct);

    unsigned short m_showStats;
    unsigned short m_storeStats;
};

class CStatisticsOverall : public CStatisticsScreen
{
public:
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void CalculateValues();
    virtual bool OnKeyDown(unsigned int);
    virtual bool OnWindowOpen(unsigned int, bool);
    virtual bool OnWindowClose(unsigned int, bool);

    bool m_calculated;
    sStatStruct m_total;
};

class CBar : public CWinEvent<ZWINGROUP>
{
public:
    CBar();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void LoadInit();
    virtual void End();
    virtual int Command(unsigned short, void*);
    void UpdateBar();

    unsigned short m_setSize;
    unsigned int m_frameRef;
    unsigned int m_barRef;
    ZWINOBJ* m_bar;
    int m_value;
    int m_color;
    float m_step;
    float m_width;
    float m_height;
    int m_unknown_0094[3];
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_StatisticsLevel_ClassInfo(
    "ZWINDOW_StatisticsLevel", sizeof(CStatisticsLevel), 0, "StatisticsLevel", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CStatisticsLevel>::AllocOne);
__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_StatisticsOverall_ClassInfo(
    "ZWINDOW_StatisticsOverall", sizeof(CStatisticsOverall), 0, "StatisticsOverall", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CStatisticsOverall>::AllocOne);
__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_Bar_ClassInfo(
    "ZWINGROUP_Bar", sizeof(CBar), 0, "Bar", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CBar>::AllocOne);

sStatStruct CStatisticsScreen::m_Stats;

void CStatisticsScreen::ReadInputs(DBREAD& input)
{
    m_returnWindow = input;
    m_stealthBar = input;
    m_aggressionBar = input;
    m_rating = input;
    m_timeUsed = input;
    m_texts = input;
    m_exitWindow = input;
}

void CStatisticsScreen::SetupGrids()
{
    m_grid[0][0] = 35;
    m_grid[0][1] = 35;
    m_grid[0][2] = 20;
    m_grid[0][3] = 6;
    m_grid[0][4] = 6;
    m_grid[0][5] = 5;
    m_grid[0][6] = 23;
    m_grid[0][7] = 29;
    m_grid[1][0] = 4;
    m_grid[1][1] = 35;
    m_grid[1][2] = 20;
    m_grid[1][3] = 6;
    m_grid[1][4] = 6;
    m_grid[1][5] = 5;
    m_grid[1][6] = 23;
    m_grid[1][7] = 23;
    m_grid[2][0] = 24;
    m_grid[2][1] = 12;
    m_grid[2][2] = 12;
    m_grid[2][3] = 20;
    m_grid[2][4] = 3;
    m_grid[2][5] = 28;
    m_grid[2][6] = 28;
    m_grid[2][7] = 21;
    m_grid[3][0] = 36;
    m_grid[3][1] = 36;
    m_grid[3][2] = 4;
    m_grid[3][3] = 3;
    m_grid[3][4] = 20;
    m_grid[3][5] = 14;
    m_grid[3][6] = 14;
    m_grid[3][7] = 9;
    m_grid[4][0] = 36;
    m_grid[4][1] = 13;
    m_grid[4][2] = 13;
    m_grid[4][3] = 4;
    m_grid[4][4] = 20;
    m_grid[4][5] = 14;
    m_grid[4][6] = 14;
    m_grid[4][7] = 9;
    m_grid[5][0] = 31;
    m_grid[5][1] = 31;
    m_grid[5][2] = 11;
    m_grid[5][3] = 11;
    m_grid[5][4] = 2;
    m_grid[5][5] = 2;
    m_grid[5][6] = 2;
    m_grid[5][7] = 34;
    m_grid[6][0] = 18;
    m_grid[6][1] = 18;
    m_grid[6][2] = 22;
    m_grid[6][3] = 22;
    m_grid[6][4] = 25;
    m_grid[6][5] = 25;
    m_grid[6][6] = 25;
    m_grid[6][7] = 34;
    m_grid[7][0] = 18;
    m_grid[7][1] = 18;
    m_grid[7][2] = 25;
    m_grid[7][3] = 25;
    m_grid[7][4] = 25;
    m_grid[7][5] = 34;
    m_grid[7][6] = 34;
    m_grid[7][7] = 34;
}

void CStatisticsScreen::Init(ZWINDOW* window, DBREAD& input)
{
    m_level = false;
    CMenuWindow::Init(window, input);
    ReadInputs(input);
    LoadInit();
}

void CStatisticsScreen::Init2()
{
    m_geom->Hide(true);
    ScaleSubpositionsToAspect();
}

void CStatisticsScreen::LoadInit()
{
    SetupGrids();
    strcpy(m_Stats.scene, "");
    m_Stats.shotsFired = 0;
    m_Stats.closeEncounters = 0;
    m_Stats.headshots = 0;
    m_Stats.alerts = 0;
    m_Stats.enemiesKilled = 0;
    m_Stats.enemiesHarmed = 0;
    m_Stats.innocentsKilled = 0;
    m_Stats.innocentsHarmed = 0;
    m_Stats.stealth = 0;
    m_Stats.aggression = 0;
    m_Stats.seconds = 0;
    m_Stats.savesUsed = 0;
    m_aggression = 0;
    m_stealth = 0;
    float dx = 0;
    float dy = 0;
    float x = MenuLayout::OffsetX();
    float y = MenuLayout::OffsetY();
    if (g_pSysInterface->m_engine->IsLoading())
    {
        float scaled[3];
        m_geom->m_pBaseGeom->GetPos(scaled);
        dx = (scaled[0] - x) * 2;
        dy = (scaled[1] - y) * 2;
    }
    SetMenuPosition(m_geom, x > 0 ? x : 0.0f, y > 0 ? y : 0.0f, 0.0f);
    unsigned int refs[] = {m_stealthBar, m_aggressionBar, m_rating,
                           m_timeUsed, m_texts, 0};
    if (m_level)
    {
        float pos[3];
        if (g_pSysInterface->m_displayWidth >= MenuLayout::Width)
        {
            float ox = 0;
            float oy = 0;
            if (g_pSysInterface->m_engine->IsLoading())
            {
                ox = MenuLayout::Width - (g_pSysInterface->m_displayWidth + dx);
                oy = MenuLayout::Height - (g_pSysInterface->m_displayHeight + dy);
            }
            for (int i = 0; refs[i]; ++i)
            {
                ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(refs[i]);
                group->m_pBaseGeom->GetPos(pos);
                pos[0] += (g_pSysInterface->m_displayWidth - MenuLayout::Width + ox) * 0.5f;
                pos[1] += (g_pSysInterface->m_displayHeight - MenuLayout::Height + oy) * 0.5f;
                group->SetPos(pos);
            }
        }
        else
        {
            float aspect = GetSystem()->m_widthScale;
            if (aspect != 1.0f)
            {
                for (int i = 0; refs[i]; ++i)
                {
                    ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(refs[i]);
                    ScaleMenuSubpositions(group, aspect);
                }
            }
        }
    }
}

bool CStatisticsScreen::Save(ZSaveGame* save)
{
    if (!CMenuWindow::Save(save))
        return false;
    *save << m_stealth;
    *save << m_aggression;
    *save << m_returnWindow;
    *save << m_stealthBar;
    *save << m_aggressionBar;
    *save << m_rating;
    *save << m_timeUsed;
    *save << m_texts;
    *save << m_exitWindow;
    return true;
}

bool CStatisticsScreen::Load(ZLoadGame* load)
{
    if (!CMenuWindow::Load(load))
        return false;
    *load >> m_stealth;
    *load >> m_aggression;
    *load >> m_returnWindow;
    *load >> m_stealthBar;
    *load >> m_aggressionBar;
    *load >> m_rating;
    *load >> m_timeUsed;
    *load >> m_texts;
    *load >> m_exitWindow;
    LoadInit();
    return true;
}

bool CStatisticsScreen::OnCommand(unsigned int command)
{
    if (m_confirm)
    {
        m_confirm = false;
        GetSystem()->PopWindow();
        GetSystem()->RemoveSubscriber(ZWM_COMMAND, _evdata(0u), m_geom);
        return true;
    }
    if (command == 1)
        GetSystem()->PushWindow(m_returnWindow);
    else if (command == 2)
        Show(false);
    else if (command == 3)
        GetSystem()->PopWindow();
    return false;
}

bool CStatisticsScreen::OnKeyDown(unsigned int key)
{
    if (key == ZWK_CANCEL)
        return true;
    return CMenuWindow::OnKeyDown(key);
}

void CStatisticsScreen::Show(bool show)
{
    if (show)
        GetSystem()->PushWindow(m_geom);
    else if (m_exitWindow)
        GetSystem()->PushWindow(m_exitWindow);
    else
    {
        GetSystem()->SetShowMouse(false);
        g_pSysInterface->m_actions->RemoveActionMap("StatisticsScreenOpen");
        while (WindowCount(GetSystem()) > 0)
            GetSystem()->PopWindow();
        HideAll(true);
        GetSystem()->GetCamera()->DeactivateCam();
        unsigned int level = ReadSceneCom("LevelControl");
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("MSG_STATDONE", 397), (void*)1);
        g_pSysInterface->m_engine->PauseScene(false);
    }
}

inline void CStatisticsScreen::PopAll()
{
    PopMenuScenes();
}

void CStatisticsScreen::HideAll(bool hide)
{
    g_pSysInterface->m_engine->GeomRefToPtr(m_stealthBar)->Hide(hide);
    g_pSysInterface->m_engine->GeomRefToPtr(m_aggressionBar)->Hide(hide);
    g_pSysInterface->m_engine->GeomRefToPtr(m_rating)->Hide(hide);
    g_pSysInterface->m_engine->GeomRefToPtr(m_texts)->Hide(hide);
    g_pSysInterface->m_engine->GeomRefToPtr(m_timeUsed)->Hide(hide);
}

const char* CStatisticsScreen::s_asRatings[] = {
    "Amateur", "Apprentice", "Butcher", "ButtonMan", "Cleaner",
    "Executioner", "Expert", "FFuchs", "Fool", "Ghost",
    "Goon", "HatchetMan", "HenchMan", "HiredGun", "Iceman",
    "KimBo", "LLKlauwn", "LaederBoessen", "MassMurderer", "Moron",
    "Natural", "NinjaExtraordinaire", "Postal", "Professional", "Prospect",
    "Psychopath", "Retard", "Roulade", "Shadow", "SilentAssassin",
    "Slaugtherer", "Slayer", "Sloth", "Slowhand", "Sociopath",
    "Specialist", "Thug", "Wannabe", "Wimp"
};

static inline int RankBand(unsigned int value, bool first)
{
    if (first ? value <= 2 : value < 2)
        return 0;
    if (value < 25)
        return 1;
    if (value < 38)
        return 2;
    if (value < 50)
        return 3;
    if (value < 64)
        return 4;
    if (value < 76)
        return 5;
    return value < 85 ? 6 : 7;
}

// VC6 folds the cursor guard on the first name comparison into the loop
// test here and in the numbered rows. Both guards affect loop alignment.
static inline void SetStatisticsText(ZGEOM* group, const char* text)
{
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
    {
        if (geom && !strcmp(geom->Name(), "Text"))
        {
            static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->SetText(text);
            break;
        }
    }
}

void CStatisticsScreen::ShowValues(sStatStruct stats)
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->Pause(true);
    ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(m_texts);
    unsigned int values[10];
    values[0] = stats.shotsFired;
    values[1] = stats.closeEncounters;
    values[2] = stats.headshots;
    values[3] = stats.alerts;
    values[4] = stats.enemiesKilled;
    values[5] = stats.enemiesHarmed;
    values[6] = stats.innocentsKilled;
    values[7] = stats.innocentsHarmed;
    for (int i = 0; i < 10; ++i)
    {
        char name[16], text[32];
        g_pSysInterface->BeforeFormat()->SPrintF(name, "%dVal", i);
        g_pSysInterface->BeforeFormat()->SPrintF(text, "%d", i);
        // Layout data must provide every numbered value label.
        ZCHAROBJ* value;
        for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
        {
            if (geom && !strcmp(geom->Name(), name))
            {
                value = static_cast<ZCHAROBJ*>(geom->m_pExtraGeom);
                value->SetColor(0x707a8cu);
            }
            else if (geom->IsDerivedFrom(ZCHAROBJ::TypeID) && !strcmp(geom->Name(), text))
                static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->SetColor(0xa3b1ccu);
        }
        if (i == 8)
        {
            int difficulty = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
            const char* label;
            switch (difficulty)
            {
            case 1:
                label = GetInterfaceText("Easy");
                break;
            case 2:
                label = GetInterfaceText("Medium");
                break;
            case 3:
                label = GetInterfaceText("Hard");
                break;
            default:
                label = "";
            }
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%s", label);
        }
        else if (i == 9)
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%d", stats.savesUsed);
        else
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%d", values[i]);
        value->SetText(text);
    }
    int bar[2];
    bar[0] = m_stealth;
    bar[1] = 0xc80;
    m_geom->SendCommand(m_stealthBar, REH2_REGISTER_MESSAGE("MSG_SETSIZE", 494), bar);
    bar[0] = m_aggression;
    bar[1] = 0x690000;
    m_geom->SendCommand(m_aggressionBar, REH2_REGISTER_MESSAGE("MSG_SETSIZE", 497), bar);
    int aggression = RankBand(m_aggression, true);
    int stealth = RankBand(m_stealth, false);
    const char* key = s_asRatings[m_grid[aggression][stealth]];
    const char* rank = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "AllLevels/Statistics/Ranking", key);
    SetStatisticsText(g_pSysInterface->m_engine->GeomRefToPtr(m_rating), rank);

    unsigned int time = stats.seconds;
    unsigned int seconds = time % 60;
    time /= 60;
    unsigned int minutes = time % 60;
    time /= 60;
    unsigned int hours = time % 24;
    unsigned int days = time / 24;
    char duration[16];
    if (!days)
        g_pSysInterface->BeforeFormat()->SPrintF(duration, "%02d:%02d:%02d", hours, minutes, seconds);
    else
        g_pSysInterface->BeforeFormat()->SPrintF(duration, "%02d:%02d:%02d:%02d", days, hours, minutes, seconds);
    SetStatisticsText(g_pSysInterface->m_engine->GeomRefToPtr(m_timeUsed), duration);
}

bool CStatisticsScreen::OnWindowOpen(unsigned int sender, bool opening)
{
    CMenuWindow::OnWindowOpen(sender, opening);
    if (opening)
        ShowValues(m_Stats);
    HideAll(false);
    return false;
}

bool CStatisticsScreen::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    HideAll(true);
    return false;
}

void CStatisticsLevel::Init2()
{
    CStatisticsScreen::Init2();
    HideAll(true);
}

void CStatisticsLevel::Load2()
{
}

void CStatisticsLevel::LoadInit()
{
    m_level = true;
    CStatisticsScreen::LoadInit();
    SetSceneGeomRef("rSTATISTICS", m_geom);
    m_showStats = REH2_REGISTER_MESSAGE("MSG_SHOWSTATS", 677);
    m_storeStats = REH2_REGISTER_MESSAGE("MSG_STORESTATS", 678);
}

// The store path converts an unsigned sum to double. Award selection
// interprets that sum as signed first. Both use the same seven weights.
#define AGGRESSION_POINTS(stats) \
    ((stats).shotsFired * 2 + (stats).closeEncounters + (stats).headshots \
        + (stats).enemiesKilled * 3 + (stats).enemiesHarmed \
        + (stats).innocentsKilled * 6 + (stats).innocentsHarmed * 3)

static inline int Aggression(double points)
{
    return (int)((1.0 / (1.0 + exp(-0.01 * points)) - 0.5) * 200);
}

template<class T>
static inline void SetStealth(T& stealth, const sStatStruct& stats)
{
    if (stats.alerts <= 0 && stats.closeEncounters <= 0)
        stealth = 100;
    else
        stealth = (int)(pow(0.9, stats.alerts + stats.closeEncounters) * 100);
}

static inline bool Qualifies(const sStatStruct& stats)
{
    return stats.aggression <= 2 && stats.stealth > 85;
}

int CStatisticsLevel::Command(unsigned short message, void* data)
{
    if (message == m_showStats)
    {
        g_pSysInterface->m_engine->PauseScene(true);
        sStatStruct* stats = static_cast<sStatStruct*>(data);
        m_Stats = *stats;
        CalculateAward(*stats);
        StoreValues(false);
        ShowValues(m_Stats);
        CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
        MYSTR highest;
        bool found = global->GetVal("strHighestCompletedScene", highest) != 0;
        if (!found || !strcmp(highest, "C1-1") || g_pSysInterface->GetOption("FullLevelList", 0))
        {
            ZCONTROL* control = FindControl(1);
            if (control)
                control->Disable();
        }
        Show(true);
    }
    else if (message == m_storeStats)
    {
        if (data)
        {
            g_pSysInterface->m_engine->PauseScene(true);
            sStatStruct* stats = static_cast<sStatStruct*>(data);
            strcpy(m_Stats.scene, stats->scene);
            m_Stats.shotsFired = stats->shotsFired;
            m_Stats.closeEncounters = stats->closeEncounters;
            m_Stats.headshots = stats->headshots;
            m_Stats.alerts = stats->alerts;
            m_Stats.enemiesKilled = stats->enemiesKilled;
            m_Stats.enemiesHarmed = stats->enemiesHarmed;
            m_Stats.innocentsKilled = stats->innocentsKilled;
            m_Stats.innocentsHarmed = stats->innocentsHarmed;
            m_Stats.seconds = stats->seconds;
            m_Stats.savesUsed = stats->savesUsed;
            StoreValues(false);
        }
        else if (m_exitWindow)
        {
            g_pSysInterface->m_engine->PauseScene(true);
            GetSystem()->GetCamera()->ActivateCam();
            REF osd = ReadSceneCom("rOSD");
            SetMenuBackground(m_geom, osd, true, 757);
            GetSystem()->PushWindow(m_exitWindow);
        }
        else
            StoreValues(true);
    }
    else
        CStatisticsScreen::Command(message, data);
    return 0;
}

void CStatisticsLevel::StoreValues(bool save)
{
    if (!save)
    {
        CSaveInv inv;
        m_aggression = Aggression(AGGRESSION_POINTS(m_Stats));
        m_Stats.aggression = m_aggression;
        SetStealth(m_stealth, m_Stats);
        m_Stats.stealth = m_stealth;
        inv.SetStatistics(m_Stats);
    }
    int nextSlot = 0;
    CSaveInv inventory;
    REFTAB32 slots;
    inventory.GetHeaders(&slots);
    int index = 0;
    {
        RefRun it;
        REH2_FOR_EACH_REF(&slots, it, slot)
        {
            CHeader::HeaderData header = inventory.GetHeader(slot);
            if (!header.slot)
                slots.RunDelRef(&it);
            else
                header.CheckSlotGap(index, nextSlot);
        }
    }
    if (!nextSlot)
        nextSlot = ++index;
    int difficulty = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
    inventory.Save(nextSlot, difficulty, true, save);
}

void CStatisticsLevel::Show(bool show)
{
    unsigned int osd = ReadSceneCom("rOSD");
    if (osd)
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_STATSHIDEOSD", 885), &show);
    if (show)
    {
        GetSystem()->GetCamera()->ActivateCam();
        if (!g_pSysInterface->m_useGameController)
            GetSystem()->SetShowMouse(true);
        HideAll(false);
        GetSystem()->PushWindow(m_geom);
    }
    else
        CStatisticsScreen::Show(false);
}

bool CStatisticsLevel::OnWindowOpen(unsigned int sender, bool opening)
{
    CStatisticsScreen::OnWindowOpen(sender, opening);
    ShowValues(m_Stats);
    if (opening)
    {
        m_confirm = false;
        if (m_bonusWeapon)
        {
            const char* heading = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                "AllLevels/Interface/", "BonusWeapon");
            const char* name = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                "AllLevels/Items/LongNames/", m_bonusWeapon);
            ZWINDOW* dialog = static_cast<ZWINDOW*>(GetSystem()->FindGeom("McErrorDialog", 0));
            if (dialog)
            {
                m_confirm = true;
                GetSystem()->AddSubscriber(ZWM_COMMAND, _evdata(0u), m_geom, 10.0f, false);
            }
            else
            {
                m_confirm = false;
                dialog = static_cast<ZWINDOW*>(GetSystem()->FindGeom("SaveErrorDialogSelector", 0));
            }
            char message[512];
            g_pSysInterface->BeforeFormat()->SPrintF(message, "%s\n\n\n%s", heading, name);
            ZCHAROBJ* headline = static_cast<ZCHAROBJ*>(dialog->FindGeom("Headline", 0));
            if (headline)
                headline->Clear();
            ZCHAROBJ* text = static_cast<ZCHAROBJ*>(dialog->FindGeom("ErrorText", 0));
            if (!text)
                text = static_cast<ZCHAROBJ*>(dialog->FindGeom("Buttons\\Message", 0));
            if (text)
            {
                text->m_lineSpacing = -4;
                text->SetText(message);
            }
            // Windows still positions the label if both lookups failed.
            text->SetPos(text->m_pBaseGeom->Pos()[0], 10.0f, 0.0f);
            ZCHAROBJ* cancel = static_cast<ZCHAROBJ*>(dialog->FindGeom("Buttons\\Cancel\\Normal", 0));
            if (cancel)
                cancel->SetTextId("AllLevels/Statistics", "Continue");
            float center[3], size[3];
            dialog->CalcRealCenSize(center, size);
            CenterMenuBounds(center, size);
            dialog->SetPos(center);
            GetSystem()->PushWindow(dialog);
        }
    }
    else
    {
        unsigned int osd = ReadSceneCom("rOSD");
        if (osd)
        {
            bool hide = true;
            m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_STATSHIDEOSD", 957), &hide);
        }
    }
    return false;
}

void CStatisticsLevel::CalculateAward(sStatStruct stats)
{
    bool rifle = false;
    CSaveInv inv;
    const int points = static_cast<int>(AGGRESSION_POINTS(stats));
    int aggression = Aggression(points);
    int stealth;
    SetStealth(stealth, stats);
    m_bonusWeapon = 0;
    // The current mission uses a stricter aggression test than saved missions.
    if (aggression < 2 && stealth > 85)
    {
        int count = inv.GetNrChooseable();
        bool found = false;
        int i;
        for (i = 0; i < count; ++i)
            if (!strcmp(inv.GetChooseable(i), "GunHardballerSilenced_PICKUP"))
            {
                found = true;
                break;
            }
        if (!found)
        {
            m_bonusWeapon = "GunHardballerSilenced_PICKUP";
            inv.AddChooseableWeapon(m_bonusWeapon);
            inv.SelectWeapon(m_bonusWeapon, true);
        }
        else
        {
            found = false;
            for (i = 0; i < count; ++i)
                if (!strcmp(inv.GetChooseable(i), "GunSawnOffShotgun"))
                {
                    found = true;
                    break;
                }
            if (!found)
            {
                m_bonusWeapon = "GunSawnOffShotgun";
                inv.AddChooseableWeapon(m_bonusWeapon);
                inv.SelectWeapon(m_bonusWeapon, true);
            }
        }

        inv.GetNrStatistics();
        sStatStruct previous;
        if (!strcmp(stats.scene, "C6-3"))
        {
            previous = inv.GetStatistics("C6-2");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C6-1");
            if (Qualifies(previous))
                rifle = true;
        }
        else if (!strcmp(stats.scene, "C5-3"))
        {
            previous = inv.GetStatistics("C5-2");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C5-1");
            if (Qualifies(previous))
                rifle = true;
        }
        if (!strcmp(stats.scene, "C4-3"))
        {
            previous = inv.GetStatistics("C4-2");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C4-1");
            if (Qualifies(previous))
                rifle = true;
        }
        else if (!strcmp(stats.scene, "C3-3"))
        {
            previous = inv.GetStatistics("C3-2b");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C3-2a");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C3-1");
            if (Qualifies(previous))
                rifle = true;
        }
        else if (!strcmp(stats.scene, "C2-4"))
        {
            previous = inv.GetStatistics("C2-3");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C2-2");
            if (Qualifies(previous))
                previous = inv.GetStatistics("C2-1");
            if (Qualifies(previous))
                rifle = true;
        }

        if (rifle)
        {
            count = inv.GetNrChooseable();
            found = false;
            for (i = 0; i < count; ++i)
                if (!strcmp(inv.GetChooseable(i), "RifleM4A1"))
                {
                    found = true;
                    break;
                }
            if (!found)
            {
                m_bonusWeapon = "RifleM4A1";
                inv.AddChooseableWeapon(m_bonusWeapon);
                inv.SelectWeapon(m_bonusWeapon, true);
            }
        }
    }
}

void CStatisticsOverall::Init2()
{
    m_calculated = false;
    CStatisticsScreen::Init2();
}

bool CStatisticsOverall::Save(ZSaveGame* save)
{
    if (!CStatisticsScreen::Save(save))
        return false;
    *save << m_calculated;
    return true;
}

bool CStatisticsOverall::Load(ZLoadGame* load)
{
    if (!CStatisticsScreen::Load(load))
        return false;
    *load >> m_calculated;
    return true;
}

void CStatisticsOverall::CalculateValues()
{
    if (m_calculated)
        return;
    strcpy(m_total.scene, "");
    m_total.shotsFired = 0;
    m_total.closeEncounters = 0;
    m_total.headshots = 0;
    m_total.alerts = 0;
    m_total.enemiesKilled = 0;
    m_total.enemiesHarmed = 0;
    m_total.innocentsKilled = 0;
    m_total.innocentsHarmed = 0;
    m_total.stealth = 0;
    m_total.aggression = 0;
    m_total.seconds = 0;
    m_total.savesUsed = 0;
    m_aggression = 0;
    m_stealth = 0;
    CSaveInv inv;
    int count = inv.GetNrStatistics();
    for (int i = 0; i < count; ++i)
    {
        sStatStruct value;
        value = inv.GetStatistics(i);
        m_total.shotsFired += value.shotsFired;
        m_total.closeEncounters += value.closeEncounters;
        m_total.headshots += value.headshots;
        m_total.alerts += value.alerts;
        m_total.enemiesKilled += value.enemiesKilled;
        m_total.enemiesHarmed += value.enemiesHarmed;
        m_total.innocentsKilled += value.innocentsKilled;
        m_total.innocentsHarmed += value.innocentsHarmed;
        m_total.seconds += value.seconds;
        m_total.savesUsed += value.savesUsed;
        m_aggression += value.aggression;
        m_stealth += value.stealth;
    }
    if (count)
    {
        m_aggression /= count;
        m_stealth /= count;
    }
    m_calculated = true;
}

bool CStatisticsOverall::OnKeyDown(unsigned int key)
{
    if (key == ZWK_CANCEL)
    {
        GetSystem()->PopWindow();
        return true;
    }
    return false;
}

bool CStatisticsOverall::OnWindowOpen(unsigned int sender, bool opening)
{
    CStatisticsScreen::OnWindowOpen(sender, opening);
    if (opening)
    {
        CalculateValues();
        ShowValues(m_total);
    }
    return false;
}

bool CStatisticsOverall::OnWindowClose(unsigned int sender, bool closing)
{
    CStatisticsScreen::OnWindowClose(sender, closing);
    return false;
}

CBar::CBar()
{
    m_setSize = REH2_REGISTER_MESSAGE("MSG_SETSIZE", 1221);
}

void CBar::Init(ZWINGROUP* group, DBREAD& input)
{
    CWinEvent<ZWINGROUP>::Init(group, input);
    m_frameRef = input;
    m_barRef = input;
}

void CBar::Init2()
{
    ZWINOBJ* frame = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_frameRef));
    if (frame)
        frame->Hide(false);
    LoadInit();
    m_bar->Hide(false);
    m_bar->SetColor(0u);
    float* size = frame->m_pBaseGeom->Size();
    m_width = (size[0] * 2 - 12.0f) * 0.25f;
    m_height = (size[1] * 2 - 12.0f) * 0.25f;
    float scale[2] = {m_width, m_height};
    m_bar->SetScale(scale, false);
    m_step = m_width * 0.01f;
}

bool CBar::Save(ZSaveGame* save)
{
    CWinEvent<ZWINGROUP>::Save(save);
    *save << m_frameRef;
    *save << m_barRef;
    *save << m_width;
    *save << m_height;
    *save << m_step;
    *save << m_value;
    *save << m_color;
    return true;
}

bool CBar::Load(ZLoadGame* load)
{
    CWinEvent<ZWINGROUP>::Load(load);
    *load >> m_frameRef;
    *load >> m_barRef;
    *load >> m_width;
    *load >> m_height;
    *load >> m_step;
    *load >> m_value;
    *load >> m_color;
    LoadInit();
    return true;
}

void CBar::LoadInit()
{
    m_bar = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_barRef));
    m_setSize = REH2_REGISTER_MESSAGE("MSG_SETSIZE", 1295);
}

void CBar::End()
{
}

int CBar::Command(unsigned short message, void* data)
{
    if (message == m_setSize)
    {
        if (data)
        {
            int* values = static_cast<int*>(data);
            m_value = values[0];
            m_color = values[1];
            UpdateBar();
        }
    }
    else
        return CWinEvent<ZWINGROUP>::Command(message, data);
    return 0;
}

void CBar::UpdateBar()
{
    float scale[2] = {float_floor(m_value * m_step), m_height};
    m_bar->SetScale(scale, false);
    m_bar->SetColor(static_cast<unsigned int>(m_color));
}
#undef AGGRESSION_POINTS
