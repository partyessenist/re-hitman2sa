#include "hitman2/gui/MainMenu.h"
#include "engine/zwindows/zwinpic.h"
#include "hitman2/characters/globalval.h"
#include "engine/zwindows/winsys.h"
#include "hitman2/gui/menu_window_inline.h"
#include "engine/zwindows/zcontrol.h"
#include "engine/zwindows/osdsound_inline.h"
#include "engine/geomsbase/zroom.h"
#include "hitman2/gui/display_inline.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/characters/difficulty.h"
#include "hitman2/gui/menu_sound_inline.h"
#include "engine/system/progressbar_inline.h"
#include "engine/timetype_math.inl"
#include "hitman2/gui/gfxhandler_hitman2.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "hitman2/gui/menu_position_inline.h"
#include "engine/system/actions.h"
#include "engine/system/actionmapdefinition.h"
#include <string.h>
#include "engine/geomsbase/zgroup.h"

// SLUS global. Windows type and placement are inferred from storage order.
int Link_MainMenu = 0;

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_MenuWindow_ClassInfo(
    "ZWINDOW_MenuWindow", sizeof(CMenuWindow), 0, "MenuWindow", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::End | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMenuWindow>::AllocOne);

void CMenuWindow::Init(ZWINDOW*, DBREAD&)
{
    m_groupFade = 1.0f;
    m_fade = 1.0f;
    m_fadeOutGroup = 0;
    m_openTime = TIMETYPE();
    m_soundTime = TIMETYPE();
    m_soundEnabled = true;
    m_aspect = 0.0f;
    m_scaled = false;
    if (g_pSysInterface->m_sound)
    {
        InitOSDSounds(m_soundSet, m_cursor, m_enter, m_exit);
    }
    else
    {
        m_soundSet = 0;
        m_cursor = 0;
        m_enter = 0;
        m_exit = 0;
    }
    const char* rout = m_routInfo->RoutName();
    if (!stricmp(rout, "MenuWindow"))
        ScaleSubpositionsToAspect();
}

void CMenuWindow::Load3()
{
    if (m_aspect != 0.0f)
        UndoScaleSubpositionsToAspect(m_aspect);
    if (m_scaled)
        ScaleSubpositionsToAspect();
}

void CMenuWindow::ScaleSubpositionsToAspect()
{
    m_scaled = true;
    float aspect = GetSystem()->m_widthScale;
    if (aspect == 1.0f)
    {
        m_aspect = 0.0f;
        return;
    }
    ScaleMenuSubpositions(m_geom, aspect);
    m_aspect = aspect;
}

void CMenuWindow::UndoScaleSubpositionsToAspect(float aspect)
{
    float inverse = 1.0f / aspect;
    if (inverse != 1.0f)
    {
        ScaleMenuSubpositions(m_geom, inverse);
        m_aspect = inverse;
    }
}

// The Windows override also refreshes the focused slider after dispatch.
bool CMenuWindow::WndMessage(ZWMEVENT* event)
{
    bool handled = CWinEvent<ZWINDOW>::WndMessage(event);
    if (event->message == ZWM_SLIDER_CHANGE)
    {
        ZGEOM* control = g_pSysInterface->m_engine->GeomRefToPtr(event->First());
        if (control == GetSystem()->GetFocusedControl())
            ShowSelectButton(static_cast<ZCONTROL*>(control), true);
    }
    return handled;
}

#include "hitman2/gui/saveinv.h"
#include "hitman2/gui/confirmationdialog.h"
#include "engine/drawing/renderbasedll.h"
#include "hitman2/gui/interface_text_inline.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"

bool CMenuWindow::OnWindowOpen(unsigned int, bool)
{
    m_fade = 0.0f;
    m_groupFade = -1.0f;
    Activate(EventType::FrameUpdate | RoutCase::UpdateWhenPaused);
    ZGROUP* group = static_cast<ZGROUP*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_fadeOutGroup));
    if (group)
        m_groupFade = -GetVisibility(group);
    GetSystem()->AddSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom, 10.0f, false);
    GetSystem()->AddSubscriber(ZWM_SLIDER_CHANGE, _evdata(0u), m_geom, 0.0f, false);
    ZCONTROL* control = static_cast<ZCONTROL*>(m_geom->GetDefaultFocus());
    if (control)
        ShowSelectButton(control, true);
    FrameUpdate();
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_CANCEL", true);
    m_openTime = g_pSysInterface->m_actTime;
    return false;
}

// Both paths read the PressToSelect_selector group. Only the show
// path tests the reference before resolving it.
static inline REF MenuSelectorRef(CMenuWindow* menu)
{
    return static_cast<CGfxHandlerHitman2*>(menu->GetSystem()->GetGfxHandler())->m_selectButton;
}

bool CMenuWindow::OnWindowClose(unsigned int, bool)
{
    const float fade = m_groupFade;
    m_groupFade = fast_fabs(fade);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_CANCEL", false);
    GetSystem()->RemoveSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom);
    GetSystem()->RemoveSubscriber(ZWM_SLIDER_CHANGE, _evdata(0u), m_geom);
    REF ref = MenuSelectorRef(this);
    ZWINGROUP* selector = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (selector)
        selector->Hide(true);
    if (m_fadeOutGroup)
        Activate(EventType::FrameUpdate | RoutCase::UpdateWhenPaused);
    else
        Deactivate(EventType::FrameUpdate | RoutCase::UpdateWhenPaused, false);
    return false;
}

float CMenuWindow::GetVisibility(ZGROUP* group)
{
    if (!group)
        group = m_geom;
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
    {
        geom->Name();
        geom->Parent()->Name();
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            return (static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->m_color >> 24) / 255.0;
    }
    return 1.0f;
}

ZCONTROL* CMenuWindow::FindControl(unsigned int id)
{
    return LookupMenuControl(m_geom, id);
}

void CMenuWindow::SetVisibility(float visibility, ZGEOM* geom)
{
    if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
        static_cast<ZWINOBJ*>(geom)->SetAlpha(static_cast<int>(visibility * 255.0f));
    else if (geom->IsDerivedFrom(ZGROUP::TypeID))
        SetVisibility(visibility, static_cast<ZGROUP*>(geom));
}

void CMenuWindow::SetVisibility(float visibility, ZGROUP* group)
{
    if (!group)
        group = m_geom;
    int alpha = static_cast<int>(visibility * 255.0f);
    for (const ZBaseGeom* geom = group->m_pBaseGeom; geom; group->RecurGetNext(&geom))
    {
        geom->Name();
        geom->Parent()->Name();
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->SetAlpha(alpha);
    }
}

void CMenuWindow::OnDeactivate()
{
    Deactivate(EventType::FrameUpdate | RoutCase::UpdateWhenPaused, false);
}

void CMenuWindow::FrameUpdate()
{
    if (m_fade != 1.0f)
    {
        m_fade += g_pSysInterface->m_displayDelta * 4.0f;
        if (m_fade >= 1.0f)
        {
            m_fade = 1.0f;
            OnDeactivate();
        }
        SetVisibility(m_fade * m_fade, static_cast<ZGROUP*>(0));
    }
    if (m_fadeOutGroup)
    {
        ZGEOM* group = g_pSysInterface->m_engine->GeomRefToPtr(m_fadeOutGroup);
        if (group && group->IsDerivedFrom(ZGROUP::TypeID))
        {
            float visibility;
            if (m_groupFade < 0.0f)
            {
                m_groupFade += g_pSysInterface->m_displayDelta * 5.0f;
                if (m_groupFade > -0.4f)
                    m_groupFade = -0.4f;
                visibility = -m_groupFade;
            }
            else
            {
                m_groupFade += g_pSysInterface->m_displayDelta * 5.0f;
                if (m_groupFade > 1.0f)
                {
                    m_groupFade = 1.0f;
                    Deactivate(EventType::FrameUpdate, false);
                }
                visibility = m_groupFade;
            }
            SetVisibility(visibility, static_cast<ZGROUP*>(group));
        }
    }
}

bool CMenuWindow::OnKeyDown(unsigned int key)
{
    if (key == ZWK_UP)
        PlaySound(m_cursor);
    else if (key == ZWK_DOWN)
        PlaySound(m_cursor);
    else if (key == ZWK_SELECT)
        PlaySound(m_enter);
    else if (key == ZWK_CANCEL)
    {
        PlaySound(m_exit);
        if (m_openTime.secs < g_pSysInterface->m_actTime.secs - 204)
            GetSystem()->PopWindow();
        return true;
    }
    return false;
}

void CMenuWindow::PlaySound(int wave)
{
    if (MenuSoundReady(m_soundTime, m_soundEnabled))
    {
        m_soundTime = g_pSysInterface->m_actTime;
        g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
    }
}

void CMenuWindow::SetFadeOutGroup(unsigned int ref)
{
    m_fadeOutGroup = ref;
    m_groupFade = 1.0f;
}

bool CMenuWindow::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_fadeOutGroup;
    *save << m_groupFade;
    *save << m_fade;
    *save << m_openTime;
    *save << m_soundTime;
    *save << m_soundSet;
    *save << m_cursor;
    *save << m_enter;
    *save << m_exit;
    *save << m_soundEnabled;
    *save << m_aspect;
    *save << m_scaled;
    int lethed = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
    *save << lethed;
    return true;
}

bool CMenuWindow::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *load >> m_fadeOutGroup;
    *load >> m_groupFade;
    *load >> m_fade;
    *load >> m_openTime;
    *load >> m_soundTime;
    *load >> m_soundSet;
    *load >> m_cursor;
    *load >> m_enter;
    *load >> m_exit;
    *load >> m_soundEnabled;
    *load >> m_aspect;
    *load >> m_scaled;
    int lethed;
    *load >> lethed;
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal("lethed", lethed);
    return true;
}

void CMenuWindow::ShowSelectButton(ZCONTROL* control, bool show)
{
    REF ref = MenuSelectorRef(this);
    if (!ref)
        return;

    ZWINGROUP* group = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (!show)
    {
        group->Hide(true);
        return;
    }
    group->Hide(false);
    ZGEOM* up = group->FindGeom("Up", 0);
    ZGEOM* down = group->FindGeom("Down", 0);
    ZGEOM* left = group->FindGeom("Left", 0);
    ZGEOM* right = group->FindGeom("Right", 0);
    ZGEOM* button = group->FindGeom("Button", 0);
    float center[3], size[3], pos[3];
    control->CalcRealCenSize(center, size);
    control->m_pBaseGeom->GetPos(pos);
    pos[0] += center[0] - size[0];
    pos[1] += center[1];
    pos[0] = floor(pos[0] + 0.5);
    pos[1] = floor(pos[1] + 0.5);
    group->SetPos(pos);
    static_cast<ZGROUP*>(control->Parent())->AttachGeom(group, false, true);
    up->Hide(true);
    down->Hide(true);
    if (control->IsDerivedFrom(CHM2Slider::TypeID))
    {
        float offset[3];
        left->Hide(false);
        left->m_pBaseGeom->GetPos(offset);
        // Both games round the left arrow Y without writing the position back.
        offset[1] = float_floor(offset[1]);
        SetVisibility(1.0f, left);
        right->Hide(false);
        SetVisibility(1.0f, right);
        right->m_pBaseGeom->GetPos(offset);
        offset[1] = float_floor(offset[1]) + 0.5f;
        offset[0] = float_floor(size[0] * 2.0f + 6.0f) + 0.5f;
        right->SetPos(offset);
        button->Hide(true);
    }
    else
    {
        left->Hide(true);
        right->Hide(true);
        button->Hide(false);
        SetVisibility(1.0f, button);
    }
}

bool CMenuWindow::OnFocusChanged(unsigned int, unsigned int current)
{
    if (current)
    {
        ZGEOM* control = g_pSysInterface->m_engine->GeomRefToPtr(current);
        ShowSelectButton(static_cast<ZCONTROL*>(control), true);
    }
    return false;
}

#pragma pack(push, 1)
class CMainMenuWindow : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Init2();
    virtual void FrameUpdate();

    unsigned int m_buildLabel;
    float m_showBuildTime;
};

class CMainMenu : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Init2();
    virtual void End();
    virtual void OnDeactivate();
    virtual void FrameUpdate();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnKeyDown(unsigned int key);

    void ShowConfirmationDialog(unsigned int command);
    void HideConfirmationDialog();
    void ShowLoadFailureDialog();
    void HideLoadFailureDialog();

    // Packed main menu control IDs. Confirmation re-enters OnCommand
    // with an internal request after the dialog is dismissed.
    enum { Start = 1, Options, Quit, LoadGame, Credits, ConfirmQuit = 31 };

    unsigned int m_load;
    unsigned int m_options;
    unsigned int m_credits;
    unsigned int m_difficulty;
    unsigned int m_confirmation;
    // SLUS supplies ExtrasMenu here. The Windows scene supplies a null reference.
    unsigned int m_extrasSlot;
    unsigned int m_loadFailure;
    unsigned int m_newGame;
    bool m_failureVisible;
    unsigned int m_pendingCommand;
    unsigned int m_frames;
    bool m_skipDeactivate;
};

class CDifficultyMenu : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnCommand(unsigned int command);
};

class CNewGameMenu : public CMenuWindow
{
public:
    enum { Back = 0, ContinueCurrentGame = 1, NewGame = 2, ConfirmNewGame = 21 };

    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnCommand(unsigned int command);

    void ShowConfirmationDialog(unsigned int command);
    void HideConfirmationDialog();

    unsigned int m_difficulty;
    unsigned int m_confirmation;
    unsigned int m_pendingCommand;
};

class CSplashScreen : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnKeyDown(unsigned int key);
    virtual void FrameUpdate();
    void NextScreen();

    REFTAB32 m_screens;
    unsigned int m_index;
    unsigned int m_current;
    float m_fade;
    float m_start;
    bool m_exit;
};

class CExtrasMenu : public CMenuWindow
{
public:
    virtual void Init2();
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_MainMenuWindow_ClassInfo(
    "ZWINDOW_MainMenuWindow", sizeof(CMainMenuWindow), 0, "MainMenuWindow", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMainMenuWindow>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_MainMenu_ClassInfo(
    "ZWINGROUP_MainMenu", sizeof(CMainMenu), 0, "MainMenu", "ZWINGROUP",
    1, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMainMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_DifficultyMenu_ClassInfo(
    "ZWINDOW_DifficultyMenu", sizeof(CDifficultyMenu), 0, "DifficultyMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CDifficultyMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_NewGameMenu_ClassInfo(
    "ZWINDOW_NewGameMenu", sizeof(CNewGameMenu), 0, "NewGameMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CNewGameMenu>::AllocOne);

void CMainMenuWindow::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    unsigned int smokeCamera = (unsigned int)input;
    unsigned int smokeRoot = (unsigned int)input;
    unsigned int backgroundCamera = (unsigned int)input;
    unsigned int backgroundRoot = (unsigned int)input;
    m_buildLabel = (unsigned int)input;
    m_showBuildTime = 0.0f;
    REFTAB32 objects;
    input.GetRefTab(&objects);
    if (input.GetType() == 11)
        (unsigned int)input;
    FlushGlobalVal("strPrevScene");
    PushGlobalVal("strPrevScene", g_pSysInterface->m_engine->GetSceneName());
    g_pSysInterface->m_currentRender->SetMaxFrameInterval(1);
    ScaleSubpositionsToAspect();

    const ZBaseGeom* geom;
    float aspect = GetSystem()->m_widthScale;
    if (aspect != 1.0f)
    {
        float scale[2] = { aspect, 1.0f };
        for (geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
        {
            if (geom->IsDerivedFrom(ZWINPIC::TypeID))
            {
                ZWINOBJ* bitmap = static_cast<ZWINOBJ*>(geom->m_pExtraGeom);
                bitmap->SetScale(scale, false);
                float position[3];
                bitmap->m_pBaseGeom->GetPos(position);
                position[0] += 0.41f;
                position[1] -= 0.8;
                bitmap->SetPos(position);
            }
        }
    }

    float offset[3];
    offset[0] = MenuLayout::MainOffsetX();
    offset[1] = MenuLayout::MainOffsetY();
    offset[2] = 0;
    RefRun run;
    REH2_FOR_EACH_REF(&objects, run, ref)
    {
        ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        float position[3];
        object->m_pBaseGeom->GetPos(position);
        vadd(position, offset);
        object->SetPos(position);
    }

    ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(smokeCamera));
    float viewport[4];
    viewport[0] = (g_pSysInterface->m_displayWidth - float(MenuLayout::Width)) / (2 * g_pSysInterface->m_displayWidth);
    viewport[1] = (g_pSysInterface->m_displayHeight - float(MenuLayout::Height)) / (2 * g_pSysInterface->m_displayHeight);
    viewport[2] = float(MenuLayout::Width) / g_pSysInterface->m_displayWidth;
    viewport[3] = float(MenuLayout::Height) / g_pSysInterface->m_displayHeight;
    if (viewport[2] > 1.0f)
    {
        camera->m_projection[0] = camera->m_projection[2];
        viewport[0] = 0;
        viewport[2] = 1;
    }
    if (viewport[3] > 1.0f)
    {
        camera->m_projection[1] = camera->m_projection[2];
        viewport[1] = 0;
        viewport[3] = 1;
    }
    camera->SetCameraRoot(smokeRoot);
    ExcludeCameraRootFromParent(smokeRoot);
    camera->m_flags = ZCAMERA::SkipClear | ZCAMERA::IgnoreGates;
    camera->m_clearMode = ZCAMERA::ClearScene;
    camera->SetViewport(viewport);
    g_pSysInterface->m_currentRender->AddCamera(camera, 500.0f);
    camera->ActivateCam();

    camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(backgroundCamera));
    camera->SetCameraRoot(backgroundRoot);
    ExcludeCameraRootFromParent(backgroundRoot);
    camera->m_flags = ZCAMERA::IgnoreGates | ZCAMERA::DisableFog | ZCAMERA::SkipPlaneCulling;
    camera->SetBackColor(0xffffff);
    camera->m_clearMode = ZCAMERA::ClearScene;
    g_pSysInterface->m_currentRender->AddCamera(camera, 100.0f);
    camera->ActivateCam();
    GetSystem()->GetCamera()->m_flags |= ZCAMERA::SkipClear;
    g_pSysCom->SetFileAndLine("Z:\\code\\hitman2\\gui\\MainMenu.cpp", 622)->UPrintF("Hitman 2 build %d", 271);
}

void CMainMenuWindow::Init2()
{
    SetMenuPosition(m_geom, MenuLayout::MainOffsetX(), MenuLayout::MainOffsetY(), 0);
    if (m_buildLabel)
    {
        ZCHAROBJ* label = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_buildLabel));
        if (label)
            label->SetText("Hitman 2 v1.01");
    }
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    if (global && global->GetVal("strCutsequenceAutostarted"))
        global->RemoveVal("strCutsequenceAutostarted", 0);
}

void CMainMenuWindow::FrameUpdate()
{
    if (g_pSysInterface->m_actions->CheckAction("ShowBuildNr1", 0) &&
        g_pSysInterface->m_actions->CheckAction("ShowBuildNr2", 0))
    {
        m_showBuildTime += g_pSysInterface->m_value;
        if (m_showBuildTime > 5.0f)
        {
            ZGEOM* label = g_pSysInterface->m_engine->GeomRefToPtr(m_buildLabel);
            if (label)
                label->Hide(false);
        }
    }
    else
        m_showBuildTime = 0.0f;
}

SInputActionDefinition ZActionMapActionsMainMenuCheat[] = {
    {"LevelMenu", ActionActivation::None, 0, 0, "GC_RIGHT2>GC_LEFT2>GC_UP>GC_DOWN>GC_SQUARE>GC_TRIANGLE>GC_CIRCLE", 0, ActionOption::Sequence},
    {"ShowBuildNr1", ActionActivation::Hold, "GC_SELECT", "0", 0, 0, 0},
    {"ShowBuildNr2", ActionActivation::Hold, "GC_LEFT2", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(MainMenuCheat, false)

void CMainMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_load = (unsigned int)input;
    m_options = (unsigned int)input;
    m_credits = (unsigned int)input;
    m_difficulty = (unsigned int)input;
    m_confirmation = (unsigned int)input;
    m_extrasSlot = (unsigned int)input;
    m_loadFailure = (unsigned int)input;
    m_newGame = (unsigned int)input;
    m_frames = 0;
    GetSystem()->AddSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom, 10.0f, false);
    GetSystem()->PushWindow(m_geom);
    m_pendingCommand = -1;
    m_skipDeactivate = true;
    Activate(EventType::FrameUpdate);
    if (g_pSysInterface->m_useGameController)
        g_pSysInterface->m_actions->AddActionMap(&ZActionMapMainMenuCheatInstance, "MainMenuCheat", 0);
}

void CMainMenu::End()
{
    if (g_pSysInterface->m_useGameController)
        g_pSysInterface->m_actions->RemoveActionMap("MainMenuCheat");
}

void CMainMenu::OnDeactivate()
{
    if (!m_skipDeactivate)
        Deactivate(EventType::FrameUpdate | RoutCase::UpdateWhenPaused, false);
}

void CMainMenu::FrameUpdate()
{
    if (m_frames == 1)
    {
        ZCONTROL* control = static_cast<ZCONTROL*>(m_geom->GetDefaultFocus());
        if (control)
            ShowSelectButton(control, true);
    }
    else
        CMenuWindow::FrameUpdate();
    ++m_frames;
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    bool failed = false;
    global->GetVal("bLoadGameFailed", &failed);
    if (failed && m_frames == 2 && !m_failureVisible)
        ShowLoadFailureDialog();
}

void CMainMenu::Init2()
{
    g_pSysInterface->m_engine->GeomRefToPtr(m_confirmation)->Hide(true);
    g_pSysInterface->m_engine->GeomRefToPtr(m_loadFailure)->Hide(true);
    m_failureVisible = false;
    GetSystem()->AddSubscriber(ZWM_KEY_DOWN, _evdata(0u), m_geom, 10.0f, false);
}

// HideConfirmationDialog clears the pending field. Save its value first.
template<class Menu>
static inline void RunConfirmedCommand(Menu* menu, unsigned int pending)
{
    menu->HideConfirmationDialog();
    menu->OnCommand(pending);
}

bool CMainMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case Start:
        if ((char*)CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "strHighestCompletedScene"))
            GetSystem()->PushWindow(m_newGame);
        else
            GetSystem()->PushWindow(m_difficulty);
        break;
    case Options:
        GetSystem()->PushWindow(m_options);
        break;
    case Quit:
        ShowConfirmationDialog(ConfirmQuit);
        break;
    case ConfirmQuit:
        g_pSysInterface->m_engine->PopAllScenes();
        break;
    case LoadGame:
        GetSystem()->PushWindow(m_load);
        break;
    case Credits:
        GetSystem()->PushWindow(m_credits);
        break;
    case 99:
        g_pSysInterface->m_engine->GetGlobalCom()->SetVal("bLoadGameFailed", false, CCOM_TYPE_BOOL);
        HideLoadFailureDialog();
        break;
    case CConfirmationDialog::Confirm:
        RunConfirmedCommand(this, m_pendingCommand);
        break;
    case CConfirmationDialog::Cancel:
        HideConfirmationDialog();
        break;
    }
    return false;
}

bool CMainMenu::OnKeyDown(unsigned int key)
{
    if (!(m_geom->m_pBaseGeom->Control() & BaseGeomControl::Hidden))
    {
        if (key == ZWK_CANCEL)
            return true;
        return CMenuWindow::OnKeyDown(key);
    }
    return false;
}

void CMainMenu::ShowConfirmationDialog(unsigned int command)
{
    ShowMenuConfirmation(this, m_confirmation, command, m_pendingCommand);
}

void CMainMenu::HideConfirmationDialog()
{
    HideMenuConfirmation(this, m_pendingCommand);
}

void CMainMenu::ShowLoadFailureDialog()
{
    GetSystem()->AddSubscriber(ZWM_COMMAND, _evdata(0u), m_geom, 10.0f, false);
    GetSystem()->PushWindow(m_loadFailure);
    m_failureVisible = true;
    ZWINGROUP* dialog = static_cast<ZWINGROUP*>(
        g_pSysInterface->m_engine->GeomRefToPtr(m_loadFailure));
    float position[3];
    CenterMenuPosition(dialog, position);
    dialog->SetPos(position);
}

void CMainMenu::HideLoadFailureDialog()
{
    GetSystem()->RemoveSubscriber(ZWM_COMMAND, _evdata(0u), m_geom);
    GetSystem()->PopWindow();
    m_failureVisible = false;
    GetSystem()->PushWindow(m_load);
}

void CDifficultyMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_geom->Hide(true);
    ScaleSubpositionsToAspect();
}

bool CDifficultyMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case Difficulty::Easy:
    case Difficulty::Medium:
    case Difficulty::Hard:
        {
            g_pSysInterface->m_engine->GetGlobalCom()->SetVal("lethed", int(command));
            SetDefaultProgressBarRect();
            g_pSysInterface->m_engine->PopAllScenes();
            const char* level = 0;
            if (g_pSysInterface->GetOption("FullLevelList", 0))
            {
                level = "C8-1";
                g_pSysInterface->m_engine->GetGlobalCom()->SetVal(
                    "strHighestCompletedScene", level, CCOM_TYPE_STRING);
            }
            g_pSysInterface->m_engine->PopScene();
            if (level)
                g_pSysInterface->m_engine->PushScene("AllLevels\\LevelMenu");
            else
                g_pSysInterface->m_engine->PushScene("Intro\\IntroSequence");
        }
        break;
    case 0:
        GetSystem()->PopWindow();
        break;
    }
    return false;
}

void CNewGameMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_difficulty = (unsigned int)input;
    m_confirmation = (unsigned int)input;
    m_geom->Hide(true);
    ScaleSubpositionsToAspect();
}

bool CNewGameMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case ContinueCurrentGame:
        SetDefaultProgressBarRect();
        g_pSysInterface->m_engine->PopAllScenes();
        if (!g_pSysInterface->GetOption("FullLevelList", 0))
            static_cast<char*>(CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "strHighestCompletedScene"));
        else
            g_pSysInterface->m_engine->GetGlobalCom()->SetVal(
                "strHighestCompletedScene", "C8-1", CCOM_TYPE_STRING);
        g_pSysInterface->m_engine->PopScene();
        g_pSysInterface->m_engine->PushScene("AllLevels\\LevelMenu");
        break;
    case NewGame:
        CConfirmationDialog::m_sMessage = GetInterfaceText("ConfirmationLoad");
        CConfirmationDialog::m_iExtraWidth = 100;
        ShowConfirmationDialog(ConfirmNewGame);
        break;
    case ConfirmNewGame:
        {
            g_pSysInterface->m_engine->GetGlobalCom()->RemoveVal("strHighestCompletedScene", 0);
            CSaveInv inventory;
            inventory.Clear();
            SetDefaultProgressBarRect();
            GetSystem()->PushWindow(m_difficulty);
        }
        break;
    case CConfirmationDialog::Confirm:
        RunConfirmedCommand(this, m_pendingCommand);
        break;
    case CConfirmationDialog::Cancel:
        HideConfirmationDialog();
        break;
    case Back:
        GetSystem()->PopWindow();
        break;
    }
    return false;
}

void CNewGameMenu::ShowConfirmationDialog(unsigned int command)
{
    ShowMenuConfirmation(this, m_confirmation, command, m_pendingCommand);
}

void CNewGameMenu::HideConfirmationDialog()
{
    HideMenuConfirmation(this, m_pendingCommand);
}

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_SplashSCreen_ClassInfo(
    "ZWINDOW_SplashSCreen", sizeof(CSplashScreen), 0, "SplashSCreen", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSplashScreen>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_ExtrasMenu_ClassInfo(
    "ZWINDOW_ExtrasMenu", sizeof(CExtrasMenu), 0, "ExtrasMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CExtrasMenu>::AllocOne);

inline void CExtrasMenu::Init2()
{
    m_geom->Hide(true);
}

inline void CSplashScreen::NextScreen()
{
    m_start = AsSeconds(g_pSysInterface->m_frameTime);
    m_fade = 0.0f;
    if (m_current)
        g_pSysInterface->m_engine->GeomRefToPtr(m_current)->Hide(true);
    if (m_index >= m_screens.Count())
    {
        if (m_exit)
            g_pSysInterface->m_engine->PopAllScenes();
        else
        {
            g_pSysInterface->m_engine->PopScene();
            g_pSysInterface->m_engine->PushScene("MainMenu");
        }
    }
    else
    {
        m_current = m_screens.GetRefNr(m_index++);
        g_pSysInterface->m_engine->GeomRefToPtr(m_current)->Hide(false);
    }
}

inline void CSplashScreen::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    input.GetRefTab(&m_screens);
    m_exit = (int)input != 0;
    m_index = 0;
    m_current = 0;
    float aspect = GetSystem()->m_widthScale;
    float scale[2] = { aspect, 1.0f };
    REFTAB* screens = &m_screens;
    if (screens)
    {
        RefRun run;
        REH2_FOR_EACH_REF(screens, run, ref)
        {
            ZWINOBJ* bitmap = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            bitmap->Hide(true);
            bitmap->SetAlpha(0);
            bitmap->SetPos(g_pSysInterface->m_displayWidth >> 1,
                g_pSysInterface->m_displayHeight >> 1, 0);
            if (aspect != 1.0f)
                bitmap->SetScale(scale, false);
        }
    }
    GetSystem()->GetCamera()->SetBackColor(-1);
    NextScreen();
    GetSystem()->AddSubscriber(ZWM_KEY_DOWN, _evdata(0u), m_geom, 10.0f, false);
    m_fade = 0.0f;
    g_pSysInterface->m_renderer->SetPopSceneFade(m_fade, 0xffffff);
}

inline bool CSplashScreen::OnKeyDown(unsigned int)
{
    m_fade = -1.0f;
    return false;
}

inline void CSplashScreen::FrameUpdate()
{
    if (g_pSysInterface->m_frameTime > TIMETYPE::FromSeconds(m_start + 25.0f))
    {
        NextScreen();
        return;
    }
    if (m_fade < 0.0f)
    {
        m_fade += 10.0f * g_pSysInterface->m_frameDelta;
        if (m_fade >= 0.0f)
        {
            m_fade = 0.0f;
            NextScreen();
        }
    }
    else
    {
        m_fade += 5.0f * g_pSysInterface->m_frameDelta;
        if (m_fade >= 1.0f)
            m_fade = 1.0f;
    }
    unsigned int alpha = (int)(m_fade * m_fade * 255.0f);
    static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_current))->SetAlpha(alpha);
}
