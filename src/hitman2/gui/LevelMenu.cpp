#include "engine/system/actionmapdefinition.h"
#include "engine/zwindows/zbutton.h"
#include "hitman2/gui/MainMenu.h"
#include "hitman2/characters/globalval.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zcontrol.h"
#include "engine/zwindows/zpanel.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/gui/saveinv.h"
#include "hitman2/gui/menu_position_inline.h"
#include <string.h>

#pragma pack(push, 1)
class CLevelMenu : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void End();
    virtual void Init2();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual bool OnKeyDown(unsigned int key);
    virtual void FrameUpdate();

    // The SLUS symbol preserves the spelling s_asNexLevelname.
    struct LevelProgression
    {
        const char* completed;
        const char* next;
    };
    static LevelProgression s_asNexLevelname[21];

    void SetLevelScenes(const char* scene, const char* next)
    {
        m_scene = scene;
        m_nextScene = next;
    }

    void SetInventoryOrBriefing(const char* last, const char* level, const char* briefing, const char* next)
    {
        if (last && strcmp(last, level))
            SetLevelScenes("InventoryMenu", next);
        else
            SetLevelScenes(briefing, next);
    }

    const char* m_scene;
    const char* m_nextScene;
    const char* m_lastAvailable;
    unsigned int m_bitmap;
    bool m_closing;
    int m_width;
    int m_height;
};
#pragma pack(pop)

CLevelMenu::LevelProgression CLevelMenu::s_asNexLevelname[21] = {
    {"C0-1", "C1-1"},
    {"C1-1", "C2-1"},
    {"C2-1", "C2-2"},
    {"C2-2", "C2-3"},
    {"C2-3", "C2-4"},
    {"C2-4", "C3-1"},
    {"C3-1", "C3-2a"},
    {"C3-2a", "C3-2b"},
    {"C3-2b", "C3-3"},
    {"C3-3", "C4-1"},
    {"C4-1", "C4-2"},
    {"C4-2", "C4-3"},
    {"C4-3", "C5-1"},
    {"C5-1", "C5-2"},
    {"C5-2", "C5-3"},
    {"C5-3", "C6-1"},
    {"C6-1", "C6-2"},
    {"C6-2", "C6-3"},
    {"C6-3", "C7-1"},
    {"C7-1", "C8-1"},
    {"C8-1", "C8-1"}
};

SInputActionDefinition ZActionMapActionsLevelMenu[] = {
    {"AllLevels", ActionActivation::None, 0, 0, "K_P>K_L>K_A>K_Y>K_A>K_L>K_L", 0, ActionOption::Sequence},
    {0}
};

REH2_ACTION_MAP(LevelMenu, false)

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_LevelMenu_ClassInfo(
    "ZWINGROUP_LevelMenu", sizeof(CLevelMenu), 0, "LevelMenu", "ZWINGROUP",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLevelMenu>::AllocOne);

void CLevelMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    (unsigned int)input;
    m_bitmap = (unsigned int)input;
    m_scene = 0;
    m_closing = false;
}

void CLevelMenu::End()
{
}

void CLevelMenu::Init2()
{
    int x = MenuLayout::OffsetX();
    int y = MenuLayout::OffsetY();
    float scale[2];
    if (g_pSysInterface->m_displayWidth < MenuLayout::Width)
    {
        x = 0;
        scale[0] = g_pSysInterface->m_displayWidth / float(MenuLayout::Width);
        scale[1] = g_pSysInterface->m_displayWidth / 448.0f;
    }
    else
        scale[0] = scale[1] = 1.0f;
    SetMenuPosition(m_geom, x, y, 0.0f);
    ZWINOBJ* bitmap = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_bitmap));
    bitmap->SetPos(x, y, 0);
    bitmap->SetScale(scale, false);
    m_geom->Hide(true);
    GetSystem()->PushWindow(m_geom);
    m_lastAvailable = 0;
    if (!g_pSysInterface->GetOption("FullLevelList", 0))
    {
        char* completed = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "strHighestCompletedScene");
        if (completed)
        {
            m_lastAvailable = 0;
            for (int i = 0; i < 21; ++i)
            {
                if (!strcmp(completed, s_asNexLevelname[i].completed))
                {
                    m_lastAvailable = s_asNexLevelname[i].next;
                    break;
                }
            }
            int removed = 0;
            if (m_lastAvailable)
            {
                for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
                {
                    if (geom->IsDerivedFrom(ZBUTTON::TypeID) && stricmp(geom->Name(), m_lastAvailable) > 0)
                    {
                        ZCONTROL* control = static_cast<ZCONTROL*>(geom->m_pExtraGeom);
                        control->Disable();
                        control->Hide(true);
                        removed += 18;
                    }
                }
                if (removed)
                {
                    ZFRAME* frame = static_cast<ZFRAME*>(m_geom->FindGeom("Buttons\\BackLight", 0));
                    int height = frame->m_height;
                    int width = frame->m_width;
                    m_height = height;
                    m_width = width;
                    height -= removed;
                    frame->SetSize(width, height);
                    static_cast<ZFRAME*>(m_geom->FindGeom("Buttons\\Border", 0))->SetSize(width, height);
                }
            }
        }
    }
    ScaleSubpositionsToAspect();
    GetSystem()->AddSubscriber(ZWM_KEY_DOWN, _evdata(0u), m_geom, 10.0f, false);
}

// Ten commands ask the briefing to enable weapon selection on replay.
static inline bool ForceWeaponSelection(CGlobalCom* global, const char* last, const char* level)
{
    if (last && strcmp(last, level))
    {
        global->SetVal("strForceWeaponSelection", "1");
        return true;
    }
    return false;
}

bool CLevelMenu::OnCommand(unsigned int command)
{
    m_geom->SetDefaultFocus(0);
    m_closing = true;
    m_nextScene = 0;
    PlaySound(m_enter);
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    const char* last = m_lastAvailable;
    {
        CSaveInv inventory;
        inventory.ClearLoadout();
    }
    switch (command)
    {
    case 1:
        SetLevelScenes("C0-1\\C0-1__LOAD", "C0-1\\C0-1__MAIN");
        break;
    case 11:
        SetLevelScenes("InventoryMenu", "C1-1\\C1-1__LOAD");
        break;
    case 21:
        SetLevelScenes("C2-1\\C2-1_Briefing", "C2-1\\C2-1__LOAD");
        break;
    case 22:
        SetLevelScenes("C2-2\\C2-2_Briefing", "C2-2\\C2-2__LOAD");
        break;
    case 23:
        ForceWeaponSelection(global, last, "C2-3");
        SetLevelScenes("C2-3\\C2-3_Briefing", "C2-3\\C2-3__LOAD");
        break;
    case 24:
        ForceWeaponSelection(global, last, "C2-4");
        SetLevelScenes("C2-4\\C2-4_Briefing", "C2-4\\C2-4__LOAD");
        break;
    case 31:
        SetLevelScenes("C3-1\\C3-1_Briefing", "C3-1\\C3-1__LOAD");
        break;
    case 321:
        ForceWeaponSelection(global, last, "C3-2a");
        SetLevelScenes("C3-2a\\C3-2a_Briefing", "C3-2a\\C3-2a__LOAD");
        break;
    case 322:
        ForceWeaponSelection(global, last, "C3-2b");
        SetLevelScenes("C3-2b\\C3-2b_Briefing", "C3-2b\\C3-2b__LOAD");
        break;
    case 33:
        ForceWeaponSelection(global, last, "C3-3");
        SetLevelScenes("C3-3\\C3-3_Briefing", "C3-3\\C3-3__LOAD");
        break;
    case 41:
        SetLevelScenes("C4-1\\C4-1_Briefing", "C4-1\\C4-1__LOAD");
        break;
    case 42:
        SetInventoryOrBriefing(last, "C4-2", "C4-2\\C4-2_Briefing", "C4-2\\C4-2__LOAD");
        break;
    case 43:
        SetInventoryOrBriefing(last, "C4-3", "C4-3\\C4-3_Briefing", "C4-3\\C4-3__LOAD");
        break;
    case 51:
        SetLevelScenes("C5-1\\C5-1_Briefing", "C5-1\\C5-1__LOAD");
        break;
    case 52:
        ForceWeaponSelection(global, last, "C5-2");
        SetLevelScenes("C5-2\\C5-2_Briefing", "C5-2\\C5-2__LOAD");
        break;
    case 53:
        ForceWeaponSelection(global, last, "C5-3");
        SetLevelScenes("C5-3\\C5-3_Briefing", "C5-3\\C5-3__LOAD");
        break;
    case 61:
        SetLevelScenes("C6-1\\C6-1_Briefing", "C6-1\\C6-1__LOAD");
        break;
    case 62:
        ForceWeaponSelection(global, last, "C6-2");
        SetLevelScenes("C6-2\\C6-2_Briefing", "C6-2\\C6-2__LOAD");
        break;
    case 63:
        ForceWeaponSelection(global, last, "C6-3");
        SetLevelScenes("C6-3\\C6-3_Briefing", "C6-3\\C6-3__LOAD");
        break;
    case 71:
        if (ForceWeaponSelection(global, last, "C7-1"))
            global->SetVal("strNoWeaponClr", "1");
        SetLevelScenes("C7-1\\C7-1_Briefing", "C7-1\\C7-1__LOAD");
        break;
    case 81:
        SetLevelScenes("C8-1\\C8-1__LOAD", "C8-1\\C8-1__LOAD");
        break;
    }
    GetSystem()->PopWindow();
    return false;
}

bool CLevelMenu::OnWindowClose(unsigned int sender, bool closing)
{
    if (closing)
    {
        m_fade = -1.0f;
        m_geom->Hide(false);
        return true;
    }
    return CMenuWindow::OnWindowClose(sender, false);
}

bool CLevelMenu::OnKeyDown(unsigned int key)
{
    if (key == ZWK_CANCEL)
        m_closing = true;
    return CMenuWindow::OnKeyDown(key);
}

void CLevelMenu::FrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction("AllLevels", 0))
    {
        for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
        {
            if (geom->IsDerivedFrom(ZBUTTON::TypeID))
            {
                ZCONTROL* control = static_cast<ZCONTROL*>(geom->m_pExtraGeom);
                control->Hide(false);
                control->Enable();
            }
        }
        static_cast<ZFRAME*>(m_geom->FindGeom("Buttons\\BackLight", 0))->SetSize(m_width, m_height);
        static_cast<ZFRAME*>(m_geom->FindGeom("Buttons\\Border", 0))->SetSize(m_width, m_height);
    }
    if (m_fade != 1.0f)
    {
        CMenuWindow::FrameUpdate();
        if (m_fade == 1.0f)
            Activate(EventType::FrameUpdate);
    }
    if (m_closing && m_fade >= 0.0f)
    {
        SetVisibility(0.0f, static_cast<ZGROUP*>(0));
        if (m_scene)
        {
            if (m_nextScene)
            {
                g_pSysInterface->m_engine->PauseScene(false);
                g_pSysInterface->m_engine->PopScene();
                g_pSysInterface->m_engine->GetGlobalCom()->SetVal("strNextScene", m_nextScene);
                PushGlobalVal("strPrevScene", g_pSysInterface->m_engine->GetSceneName());
                g_pSysInterface->m_engine->PushScene(m_scene);
            }
        }
        else
        {
            char* previous = PopGlobalVal("strPrevScene");
            // SLUS also tests the previous scene before pausing and popping.
            if (previous)
            {
                g_pSysInterface->m_engine->PauseScene(false);
                g_pSysInterface->m_engine->PopScene();
                g_pSysInterface->m_engine->PushScene(previous);
            }
            else
            {
                g_pSysInterface->m_engine->PauseScene(false);
                g_pSysInterface->m_engine->PopScene();
                g_pSysInterface->m_engine->PushScene("MainMenu");
            }
        }
    }
}
