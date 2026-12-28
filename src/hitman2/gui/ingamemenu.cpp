#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\ingamemenu.cpp"

#include "engine/system/sysinput.h"
#include "engine/zstdlib/zstring.h"
#include "engine/system/actionmapdefinition.h"
#include "hitman2/gui/MainMenu.h"
#include "hitman2/gui/confirmationdialog.h"
#include "hitman2/gui/gfxhandler_hitman2.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zlineobj.h"
#include "engine/zwindows/zpanel.h"
#include "hitman2/gui/interface_text_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zmath.h"
#include "hitman2/gui/menu_position_inline.h"
#include "hitman2/gui/menu_scene_inline.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/gui/menu_osd_inline.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/system/actions.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/audio/audio.h"
#include "engine/system/sysmemnew.h"
#include "hitman2/gui/menu_window_inline.h"

bool g_bLoadingOrSaving;
// Written by the Windows menu before opening its third destination.
extern bool g_menuCanContinue;

#pragma pack(push, 1)
class CIngameMenu : public CMenuWindow
{
public:
    enum
    {
        Options = 1, SaveGame = 2, LoadGame = 3, Quit = 4,
        Continue = 5, Restart = 6, DeleteGame = 7,
        ConfirmQuit = 41, ConfirmRestart = 61
    };

    virtual void Load2();
    virtual void Load3();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual void Init2();
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnCommand(unsigned int command);
    virtual bool OnKeyDown(unsigned int key);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);

    void ReadInputs(DBREAD& input);
    void CenterMenus();
    ZCONTROL* FindControl(unsigned int id);
    void ShowIngameMenu(bool show);
    void PopAll();
    void EnableSaveOption(bool enable);
    void ShowConfirmationDialog(unsigned int command);
    void HideConfirmationDialog();

    // The first reference is null in every packed IngameMenu. The other
    // names follow the target windows, also present in m_menus.
    REF m_menu;
    REF m_optionsMenu;
    REF m_saveMenu;
    REF m_loadMenu;
    REF m_confirmation;
    REF m_deleteMenuSelector;
    REFTAB32 m_menus;
    unsigned int m_pendingCommand;
    unsigned short m_showMenu;
    unsigned short m_enableContinue;
    unsigned short m_enableRestart;
    bool m_loading;
    bool m_canContinue;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_IngameMenu_ClassInfo(
    "ZWINDOW_IngameMenu", sizeof(CIngameMenu), 0, "IngameMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CIngameMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_ConfirmationDialog_ClassInfo(
    "ZWINDOW_ConfirmationDialog", sizeof(CConfirmationDialog), 0, "ConfirmationDialog", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CConfirmationDialog>::AllocOne);

MYSTR CConfirmationDialog::m_sMessage;
unsigned int CConfirmationDialog::m_iExtraWidth;
bool CConfirmationDialog::m_bDisableCancel;

void CConfirmationDialog::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ScaleSubpositionsToAspect();
    m_text = static_cast<ZLINEOBJ*>(m_geom->FindGeom("Confirmation", 0));
    m_sMessage = "";
    m_iExtraWidth = 0;
    m_bDisableCancel = false;
}

bool CConfirmationDialog::Load(ZLoadGame* load)
{
    if (!CMenuWindow::Load(load))
        return false;
    m_text = static_cast<ZLINEOBJ*>(m_geom->FindGeom("Confirmation", 0));
    m_sMessage = "";
    return true;
}

bool CConfirmationDialog::OnKeyDown(unsigned int key)
{
    if (key == ZWK_CANCEL)
    {
        if (m_bDisableCancel)
            return true;
        GetSystem()->Notify(ZWM_COMMAND, _evdata(static_cast<unsigned int>(Cancel)), _evdata(0u), m_geom);
        return true;
    }
    return CMenuWindow::OnKeyDown(key);
}

bool CConfirmationDialog::OnWindowOpen(unsigned int sender, bool opening)
{
    CMenuWindow::OnWindowOpen(sender, opening);
    float scale = GetSystem()->m_widthScale;
    m_text->SetPos(float_floor((scale * 280.0f + m_iExtraWidth) * 0.5f), 20.0f, 0.0f);
    m_text->SetWidth(m_iExtraWidth + 240);
    float before[3], after[3];
    m_text->m_pBaseGeom->GetSize(before);
    if (m_sMessage.Length())
        m_text->SetText(m_sMessage);
    m_text->m_pBaseGeom->GetSize(after);
    unsigned int extra = (int)((after[1] - before[1]) * 2.0f);
    static_cast<ZFRAME*>(m_geom->FindGeom("Border", 0))->SetSize(m_iExtraWidth + 280, extra + 114);
    static_cast<ZFRAME*>(m_geom->FindGeom("BackLight", 0))->SetSize(m_iExtraWidth + 280, extra + 114);
    CHM2Button* yes = static_cast<CHM2Button*>(m_geom->FindGeom("Yes", 0));
    SetMenuPosition(yes, 6.0f, extra + 64, 0.0f);
    yes->SetDimensions(m_iExtraWidth + 270, 12, 0);
    CHM2Button* no = static_cast<CHM2Button*>(m_geom->FindGeom("No", 0));
    SetMenuPosition(no, 6.0f, extra + 84, 0.0f);
    no->SetDimensions(m_iExtraWidth + 270, 12, 0);
    SetMenuPosition(m_geom, 0.0f, 0.0f, 0.0f);
    m_geom->RecalcMaxMin();
    CenterWindow(m_geom);
    ShowSelectButton(static_cast<ZCONTROL*>(m_geom->GetDefaultFocus()), true);
    return false;
}

bool CConfirmationDialog::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    m_text->SetText(GetInterfaceText("Confirmation"));
    m_sMessage = "";
    m_iExtraWidth = 0;
    m_bDisableCancel = false;
    return false;
}

void CConfirmationDialog::CenterWindow(ZWINGROUP* window)
{
    float pos[3];
    CenterMenuPosition(window, pos);
    pos[0] = float_floor(pos[0]);
    window->SetPos(pos);
}

void CIngameMenu::ReadInputs(DBREAD& input)
{
    m_menu = (REF)input;
    m_optionsMenu = (REF)input;
    m_saveMenu = (REF)input;
    m_loadMenu = (REF)input;
    input.GetRefTab(&m_menus);
    m_confirmation = (REF)input;
    m_deleteMenuSelector = (REF)input;
    m_showMenu = REH2_REGISTER_MESSAGE("MSG_SHOWINGAMEMENU", 104);
    m_enableContinue = REH2_REGISTER_MESSAGE("MSG_ENABLECONTINUE", 105);
    m_enableRestart = REH2_REGISTER_MESSAGE("MSG_ENABLERESTART", 106);
    ZGEOM* dialog = g_pSysInterface->m_engine->GeomRefToPtr(m_confirmation);
    if (dialog)
        dialog->Hide(true);
    m_canContinue = true;
}

void CIngameMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInputs(input);
    m_canContinue = true;
}

void CIngameMenu::Init2()
{
    ScaleSubpositionsToAspect();
    CenterMenus();
    SetSceneGeomRef("rINGAMEMENU", m_geom);
    m_geom->Hide(true);
    m_loading = false;
}

void CIngameMenu::CenterMenus()
{
    REFTAB* menus = &m_menus;
    if (menus)
    {
        RefRun run;
        REH2_FOR_EACH_REF(menus, run, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            float center[3], size[3];
            if (geom->IsDerivedFrom(ZWINGROUP::TypeID))
                static_cast<ZWINGROUP*>(geom)->CalcRealCenSize(center, size);
            else
            {
                geom->m_pBaseGeom->GetSize(size);
                geom->m_pBaseGeom->GetCen(center);
            }
            CenterMenuBounds(center, size);
            if (!stricmp(objectName(geom), "SaveMenu"))
                center[1] += 70.0f;
            // Windows retains this comparison with no position adjustment.
            stricmp(objectName(geom), "LoadMenu");
            if (!stricmp(objectName(geom), "DeleteMenuSelector"))
                center[1] += 70.0f;
            geom->SetPos(center);
        }
    }
}

void CIngameMenu::Load2()
{
    ReadInputs(*GetInput());
    m_loading = true;
}

void CIngameMenu::Load3()
{
    CMenuWindow::Load3();
    CenterMenus();
}

void CIngameMenu::FrameUpdate()
{
    CMenuWindow::FrameUpdate();
    m_loading = false;
}

bool CIngameMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case Options:
        GetSystem()->PushWindow(m_optionsMenu);
        break;
    case SaveGame:
        GetSystem()->PushWindow(m_saveMenu);
        break;
    case LoadGame:
        g_menuCanContinue = m_canContinue;
        GetSystem()->PushWindow(m_loadMenu);
        break;
    case Quit:
        if (m_canContinue)
            CConfirmationDialog::m_sMessage = GetInterfaceText("ConfirmationLoad");
        else
            CConfirmationDialog::m_sMessage = GetInterfaceText("Confirmation");
        CConfirmationDialog::m_iExtraWidth = 100;
        ShowConfirmationDialog(ConfirmQuit);
        break;
    case ConfirmQuit:
    {
        unsigned int level = ReadSceneCom("LevelControl");
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("RestartLevel", 261), 0);
        PopAll();
        g_pSysInterface->m_engine->PushScene("MainMenu");
        g_pSysInterface->m_engine->PauseScene(false);
        break;
    }
    case Continue:
    {
        m_geom->SendCommand(
            static_cast<unsigned int>(ReadSceneCom("rOSD")),
            REH2_REGISTER_MESSAGE("DisableAS_Open", 268), 0);
        ShowIngameMenu(false);
        break;
    }
    case Restart:
        if (m_canContinue)
            CConfirmationDialog::m_sMessage = GetInterfaceText("ConfirmationLoad");
        else
            CConfirmationDialog::m_sMessage = GetInterfaceText("Confirmation");
        CConfirmationDialog::m_iExtraWidth = 100;
        ShowConfirmationDialog(ConfirmRestart);
        break;
    case ConfirmRestart:
    {
        unsigned int level = ReadSceneCom("LevelControl");
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("RestartLevel", 283), 0);
        REF* entry = g_pSysInterface->m_engine->m_SceneStack.GetRefPtrNr(0);
        MYSTR scene = reinterpret_cast<NewScene*>(entry + 1)->_SceneName;
        PopAll();
        memcpy(const_cast<char*>(stristr(scene, "__MAIN")), "__LOAD", 6);
        g_pSysInterface->m_engine->PushScene(scene);
        g_pSysInterface->m_engine->PauseScene(false);
        break;
    }
    case DeleteGame:
        GetSystem()->PushWindow(m_deleteMenuSelector);
        break;
    case CConfirmationDialog::Confirm:
        OnCommand(m_pendingCommand);
        // Fall through and dismiss the dialog after dispatch.
    case CConfirmationDialog::Cancel:
        HideConfirmationDialog();
        break;
    }
    return false;
}

ZCONTROL* CIngameMenu::FindControl(unsigned int id)
{
    return LookupMenuControl(m_geom, id);
}

int CIngameMenu::Command(unsigned short message, void* data)
{
    if (message == m_showMenu)
        ShowIngameMenu(data != 0);
    else if (message == m_enableContinue)
    {
        m_canContinue = data != 0;
        ZCONTROL* control = FindControl(Continue);
        if (data)
        {
            control->Enable();
            m_geom->SetDefaultFocus(control);
        }
        else
        {
            control->Disable();
            ZCONTROL* other = FindControl(Quit);
            m_geom->SetDefaultFocus(other);
        }
    }
    else if (message == m_enableRestart)
    {
        ZCONTROL* control = FindControl(Restart);
        if (data)
        {
            control->Enable();
            m_geom->SetDefaultFocus(control);
        }
        else
            control->Disable();
    }
    else
        return CMenuWindow::Command(message, data);
    return 0;
}

bool CIngameMenu::OnKeyDown(unsigned int key)
{
    if (!(m_geom->m_pBaseGeom->Control() & BaseGeomControl::Hidden))
    {
        if (!m_canContinue && key == ZWK_CANCEL)
            return true;
        return CMenuWindow::OnKeyDown(key);
    }
    return false;
}

static inline void SetMenuInputOwnership(bool enabled)
{
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_SELECT", enabled);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_CANCEL", enabled);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_UP", enabled);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_DOWN", enabled);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_LEFT", enabled);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("ZW_RIGHT", enabled);
}

void CIngameMenu::ShowIngameMenu(bool show)
{
    ZCAMERA* camera = GetSystem()->GetCamera();
    if (show)
    {
        camera->ActivateCam();
        SetMenuInputOwnership(true);
        GetSystem()->PushWindow(m_geom);
    }
    else if (m_canContinue)
    {
        camera->DeactivateCam();
        while (WindowCount(GetSystem()) > 0)
            GetSystem()->PopWindow();
        SetMenuInputOwnership(false);
    }
}

void CIngameMenu::PopAll()
{
    PopMenuScenes();
}

void CIngameMenu::EnableSaveOption(bool enable)
{
    ZCONTROL* control = LookupMenuControl(m_geom, SaveGame);
    if (control)
    {
        if (enable)
            control->Enable();
        else
            control->Disable();
    }
}

bool CIngameMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    CMenuWindow::OnWindowOpen(sender, opening);
    ResolveReference(ReadSceneCom("LevelControlCode"));
    EnableSaveOption(m_canContinue && striwcmp(g_pSysInterface->m_engine->GetSceneName(), "*C0-2__MAIN*"));
    if (opening)
    {
        g_bLoadingOrSaving = false;
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->Pause(true);
        REF osd = ReadSceneCom("rOSD");
        SetMenuBackground(m_geom, osd, true, 457);
        GetSystem()->SetShowMouse(true);
        g_pSysInterface->m_engine->PauseScene(true);
        unsigned int level = ReadSceneCom("LevelControl");
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("IngameMenuOpened", 462), (void*)1);
    }
    return false;
}

bool CIngameMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    if (closing)
    {
        if (g_pSysInterface->m_sound && !g_bLoadingOrSaving)
            g_pSysInterface->m_sound->Pause(false);
        REF osd = ReadSceneCom("rOSD");
        SetMenuBackground(m_geom, osd, false, 475);
        GetSystem()->SetShowMouse(false);
        g_pSysInterface->m_engine->PauseScene(false);
        unsigned int level = ReadSceneCom("LevelControl");
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("IngameMenuOpened", 480), 0);
        g_pSysInterface->m_actions->ResetActionMap("InventorySelectionClosed");
    }
    return false;
}

void CIngameMenu::ShowConfirmationDialog(unsigned int command)
{
    ShowMenuConfirmation(this, m_confirmation, command, m_pendingCommand);
}

void CIngameMenu::HideConfirmationDialog()
{
    HideMenuConfirmation(this, m_pendingCommand);
}

SInputActionDefinition ZActionMapActionsMissingController[] = {
    {"StartButton", ActionActivation::Release, "K_ESCAPE", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(MissingController, false)

#pragma pack(push, 1)
class CMissingControllerDialog : public CMenuWindow
{
public:
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void FrameUpdate();
    virtual int Command(unsigned short message, void* data);
    virtual void End();
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnKeyDown(unsigned int);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    void LoadInit();

    static bool m_bWasOsdVisible;
    static bool m_bWasInvDetailsVisible;

    int m_controller;
    unsigned short m_open;
    unsigned short m_close;
    unsigned short m_query;
    struct
    {
        unsigned char open : 1;
        unsigned char pendingOpen : 1;
        unsigned char pendingClose : 1;
        unsigned char paused : 1;
        unsigned char soundPaused : 1;
        unsigned char cameraActive : 1;
    } m_flags;
};
#pragma pack(pop)

bool CMissingControllerDialog::m_bWasOsdVisible;
bool CMissingControllerDialog::m_bWasInvDetailsVisible;

void CMissingControllerDialog::LoadInit()
{
    SetSceneGeomRef("MissingControllerDialog", m_geom, CCOM_TYPE_REF);
    m_open = REH2_REGISTER_MESSAGE("MissingControllerOpen", 516);
    m_close = REH2_REGISTER_MESSAGE("MissingControllerClose", 517);
    m_query = REH2_REGISTER_MESSAGE("IsMissingControllerOpen", 518);
    m_flags.open = m_flags.pendingOpen = false;
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapMissingControllerInstance, "MissingController", 0);
}

void CMissingControllerDialog::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_geom->Hide(true);
    LoadInit();
    ScaleSubpositionsToAspect();
}

void CMissingControllerDialog::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("MissingController");
}

bool CMissingControllerDialog::OnWindowOpen(unsigned int sender, bool opening)
{
    OnlyUpdateMe(true);
    g_pSysInput->m_missingControllerDialogOpen = true;
    float center[3], size[3];
    m_geom->CalcRealCenSize(center, size);
    SetMenuPosition(m_geom, float_floor((g_pSysInterface->m_displayWidth >> 1) - center[0]),
        float_floor((g_pSysInterface->m_displayHeight >> 1) - center[1]), 0.0f);
    unsigned int osd = ReadSceneCom("rOSD");
    m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_ISOSDVISIBLE", 549), &m_bWasOsdVisible);
    bool hide = true;
    SetMenuOSDHidden(m_geom, osd, hide, 551);
    m_flags.paused = g_pSysInterface->m_engine->IsPaused();
    g_pSysInterface->m_engine->PauseScene(true);
    ZCAMERA* camera = GetSystem()->GetCamera();
    m_flags.cameraActive = (camera->m_flags & ZCAMERA::Active) != 0;
    camera->ActivateCam();
    g_pSysInterface->m_actions->ActivateMap("MissingController");
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("StartButton", true);
    m_flags.open = true;
    m_flags.pendingClose = false;
    unsigned int cui = ReadSceneCom("CUI");
    m_bWasInvDetailsVisible = true;
    m_geom->SendCommand(cui, REH2_REGISTER_MESSAGE("HideInventory", 565), &m_bWasInvDetailsVisible);
    if (opening && g_pSysInterface->m_sound)
    {
        m_flags.soundPaused = g_pSysInterface->m_sound->IsPaused();
        g_pSysInterface->m_sound->Pause(true);
    }
    return CMenuWindow::OnWindowOpen(sender, opening);
}

bool CMissingControllerDialog::OnWindowClose(unsigned int sender, bool closing)
{
    g_pSysInput->m_missingControllerDialogOpen = false;
    OnlyUpdateMe(false);
    unsigned int cui = ReadSceneCom("CUI");
    m_geom->SendCommand(cui, REH2_REGISTER_MESSAGE("HideInventory", 579), &m_bWasInvDetailsVisible);
    if (!m_flags.paused)
        g_pSysInterface->m_engine->PauseScene(false);
    if (!m_flags.cameraActive)
        GetSystem()->GetCamera()->DeactivateCam();
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("StartButton", false);
    g_pSysInterface->m_actions->DeActivateMap("MissingController");
    m_flags.open = false;
    unsigned int osd = ReadSceneCom("rOSD");
    bool hide = !m_bWasOsdVisible;
    SetMenuOSDHidden(m_geom, osd, hide, 588);
    if (closing && g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->Pause(m_flags.soundPaused);
    return CMenuWindow::OnWindowClose(sender, closing);
}

int CMissingControllerDialog::Command(unsigned short message, void* data)
{
    if (message == m_open && !m_flags.open)
    {
        m_flags.pendingOpen = true;
        m_controller = (int)data;
        Activate(EventType::FrameUpdate);
    }
    else if (message == m_close && m_flags.open)
        GetSystem()->PopWindow();
    else if (message == m_query)
        *static_cast<bool*>(data) = (m_flags.open) != 0;
    return CMenuWindow::Command(message, data);
}

void CMissingControllerDialog::FrameUpdate()
{
    if (m_flags.pendingOpen)
    {
        m_flags.pendingOpen = false;
        GetSystem()->PushWindow(m_geom);
    }
    if (m_flags.open)
    {
        if (m_fade != 1.0f)
        {
            CMenuWindow::FrameUpdate();
            Activate(EventType::FrameUpdate);
        }
        if (m_flags.pendingClose)
        {
            m_flags.pendingClose = false;
            GetSystem()->PopWindow();
        }
        if (g_pSysInterface->m_actions->CheckAction("StartButton", 0))
            m_flags.pendingClose = true;
    }
}

bool CMissingControllerDialog::Load(ZLoadGame* load)
{
    if (!CMenuWindow::Load(load))
        return false;
    LoadInit();
    *load >> m_controller;
    load->Get(&m_flags, sizeof(m_flags));
    return true;
}

bool CMissingControllerDialog::Save(ZSaveGame* save)
{
    if (!CMenuWindow::Save(save))
        return false;
    *save << m_controller;
    save->Add(&m_flags, sizeof(m_flags));
    return true;
}

bool CMissingControllerDialog::OnKeyDown(unsigned int)
{
    return true;
}

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_MissingControllerDialog_ClassInfo(
    "ZWINDOW_MissingControllerDialog", sizeof(CMissingControllerDialog), 0, "MissingControllerDialog", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMissingControllerDialog>::AllocOne);
