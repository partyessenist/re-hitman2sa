#define REH2_OUT_OF_LINE_TIME_ADD
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\guimain.cpp"

#include "hitman2/gui/MainMenu.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zcontrol.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/ccom.h"
#include "hitman2/gui/menu_osd_inline.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/system/actions.h"
#include "hitman2/gui/guimain.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/audio/soundset_inline.h"
#include "engine/system/module_debug.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/eventsbase/action.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "hitman2/gui/selectlistdraw.h"
#include "engine/eventsbase/inventory.h"
#include "engine/drawing/renderbase.h"
#include "hitman2/gui/display_inline.h"
#include "engine/system/cconfiguration.h"
#include "hitman2/characters/zhitman2_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/resourcecollection.h"
#include "hitman2/gui/saveinv.h"
#include <stdlib.h>
#include <string.h>
#include "engine/geomsextend/itemgroups_inline.h"
#include "hitman2/gui/invdetails_inline.h"
#include "hitman2/characters/missioninventory.h"

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_CUI_ClassInfo(
    "ZWINGROUP_CUI", sizeof(CGuiMain), 0, "CUI", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CGuiMain>::AllocOne);

#include "engine/system/actionmapdefinition.h"

SInputActionDefinition ZActionMapActionsGeneralActions[] = {
    {"DropItem", ActionActivation::Release, "K_G", "0", 0, 0, 0},
    {"CloseCombat", ActionActivation::Tap, "K_1", "0", 0, 0, 0},
    {"Pistols", ActionActivation::Tap, "K_2", "0", 0, 0, 0},
    {"SMG", ActionActivation::Tap, "K_3", "0", 0, 0, 0},
    {"Rifles", ActionActivation::Tap, "K_4", "0", 0, 0, 0},
    {"Binoculars", ActionActivation::Tap, "K_5", "0", 0, 0, 0},
    {"Nightvision", ActionActivation::Tap, "K_6", "0", 0, 0, 0},
    {"Lockpick", ActionActivation::Tap, "K_7", "0", 0, 0, 0},
    {"KeyArrowUp", ActionActivation::Tap, "K_UP", "0", 0, 0, 0},
    {"KeyArrowDown", ActionActivation::Tap, "K_DOWN", "0", 0, 0, 0},
    {"SelectForward", ActionActivation::Tap, "K_W", "0", 0, 0, 0},
    {"SelectBackward", ActionActivation::Tap, "K_S", "0", 0, 0, 0},
    {"SelectRight", ActionActivation::Tap, "K_D", "0", 0, 0, 0},
    {"SelectLeft", ActionActivation::Tap, "K_A", "0", 0, 0, 0},
    {"SelectNext", ActionActivation::Tap, "M_WHEEL_DOWN", "0", 0, 0, 0},
    {"SelectPrev", ActionActivation::Tap, "M_WHEEL_UP", "0", 0, 0, 0},
    {"OSDCancel", ActionActivation::Tap, "K_ESCAPE", "0", 0, 0, 0},
    {"MapMenu", ActionActivation::Tap, "K_U", "0", 0, 0, 0},
    {"MapMenuSelect", ActionActivation::Tap, "K_J", "0", 0, 0, 0},
    {"Svedig", ActionActivation::None, 0, 0, 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(GeneralActions, false)

SInputActionDefinition ZActionMapActionsQuickInvClosed[] = {
    {"QI_OpenQuickInv", ActionActivation::Hold, "K_Q", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(QuickInvClosed, false)

SInputActionDefinition ZActionMapActionsActionSelectionClosed[] = {
    {"AS_OpenSelection", ActionActivation::Hold, "K_E", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(ActionSelectionClosed, false)

SInputActionDefinition ZActionMapActionsInventorySelectionClosed[] = {
    {"IS_OpenSelection", ActionActivation::Tap, "M_RBUTTON", "0", "0", "FireWeapon", 0},
    {0}
};

REH2_ACTION_MAP(InventorySelectionClosed, false)

SInputActionDefinition ZActionMapActionsInventorySelectionOpen[] = {
    {"IS_CloseSelection", ActionActivation::Tap, "M_RBUTTON", "0", 0, 0, 0},
    {"IS_CloseSelection2", ActionActivation::Tap, "K_T", "0", 0, 0, 0},
    {"IS_DropItem", ActionActivation::Release, "K_G", "0", 0, 0, 0},
    {"IS_Equip", ActionActivation::Release, "M_LBUTTON", "0", 0, 0, 0},
    {"IS_Toggle", ActionActivation::Tap, "M_MBUTTON", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(InventorySelectionOpen, false)

ZActionMapDefinition** GetGuiMainActionMaps()
{
    static ZActionMapDefinition* aMaps[] = {
        &ZActionMapGeneralActionsInstance, &ZActionMapQuickInvClosedInstance, &ZActionMapActionSelectionClosedInstance,
        &ZActionMapInventorySelectionClosedInstance, &ZActionMapInventorySelectionOpenInstance, 0
    };
    return aMaps;
}

CGuiMain::CGuiMain()
    : m_enter(0), m_exit(0), m_cursor(0), m_subtitleRef(0),
      m_heldItem(0), m_ref(0)
{
    memset(&m_flags, 0, sizeof(m_flags));
    m_flags.missionFailed = false;
    m_equipmentCount = 0;
    m_weaponCount = 0;
    m_WEAPONSDISPLAYSHOW = REH2_REGISTER_MESSAGE("MSG_WEAPONSDISPLAYSHOW", 119);
    m_DisableCUI = REH2_REGISTER_MESSAGE("DisableCUI", 120);
    m_EnableCUI = REH2_REGISTER_MESSAGE("EnableCUI", 121);
    m_SNIPERMODE = REH2_REGISTER_MESSAGE("MSG_SNIPERMODE", 122);
    m_GETTARGET = REH2_REGISTER_MESSAGE("MSG_GETTARGET", 123);
    m_HIDEOSD = REH2_REGISTER_MESSAGE("MSG_HIDEOSD", 124);
    m_ISOSDVISIBLE = REH2_REGISTER_MESSAGE("MSG_ISOSDVISIBLE", 125);
    m_DISABLEFRAMEUPD = REH2_REGISTER_MESSAGE("MSG_DISABLEFRAMEUPD", 126);
    m_ADDACTION = REH2_REGISTER_MESSAGE("MSG_ADDACTION", 129);
    m_REMOVEACTION = REH2_REGISTER_MESSAGE("MSG_REMOVEACTION", 130);
    m_WRITESUBTITLE = REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 133);
    m_DROPITEM = REH2_REGISTER_MESSAGE("MSG_DROPITEM", 136);
    m_LOADSELECTEDINV = REH2_REGISTER_MESSAGE("MSG_LOADSELECTEDINV", 137);
    m_SAVECURRENTINV = REH2_REGISTER_MESSAGE("MSG_SAVECURRENTINV", 138);
    m_INITSAVEINV = REH2_REGISTER_MESSAGE("MSG_INITSAVEINV", 139);
    m_FIRSTSAVEINV = REH2_REGISTER_MESSAGE("MSG_FIRSTSAVEINV", 140);
    m_LOADALLINV = REH2_REGISTER_MESSAGE("MSG_LOADALLINV", 141);
    m_STATSHIDEOSD = REH2_REGISTER_MESSAGE("MSG_STATSHIDEOSD", 144);
    m_LASTACCOMPLISHED = REH2_REGISTER_MESSAGE("MSG_LASTACCOMPLISHED", 145);
    m_SETLEVELSTATS = REH2_REGISTER_MESSAGE("MSG_SETLEVELSTATS", 146);
    m_SETHITPOINTS = REH2_REGISTER_MESSAGE("MSG_SETHITPOINTS", 149);
    m_DISPLAYINFO = REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 152);
    m_DISPLAYWARNING = REH2_REGISTER_MESSAGE("MSG_DISPLAYWARNING", 153);
    m_DISPLAYHINT = REH2_REGISTER_MESSAGE("MSG_DISPLAYHINT", 154);
    m_MISSIONFAILED = REH2_REGISTER_MESSAGE("MSG_MISSIONFAILED", 155);
    m_OSDCancel = REH2_REGISTER_MESSAGE("msg_OSDCancel", 157);
    m_OSDAddOwner = REH2_REGISTER_MESSAGE("MSG_OSDAddOwner", 158);
    m_NIGHTVISIONMODE = REH2_REGISTER_MESSAGE("MSG_NIGHTVISIONMODE", 159);
    m_DisableAS_Open = REH2_REGISTER_MESSAGE("DisableAS_Open", 160);
    m_MapMenuIsOpened = REH2_REGISTER_MESSAGE("MapMenuIsOpened", 162);
    m_ShowBlack = REH2_REGISTER_MESSAGE("ShowBlack", 163);
    m_HideInventory = REH2_REGISTER_MESSAGE("HideInventory", 164);
    for (int i = 0; i < 4; ++i)
        m_lastWeapon[i] = 0;
    m_flags.chooseInitialWeapon = true;
    m_osdOwner = 0;
    m_weaponType[0] = 0;
}

void CGuiMain::Init(ZWINGROUP*, DBREAD& input)
{
    m_hitman = 0;
    m_actionsRef = (unsigned int)input;
    m_itemListRef = (unsigned int)input;
    m_weaponsList = (unsigned int)input;
    m_quickInventoryRef = (unsigned int)input;
    m_mapMenuRef = (unsigned int)input;
    m_buttonsRef = (unsigned int)input;
    m_backBlackRef = (unsigned int)input;
    m_backgroundCameraRef = (unsigned int)input;
    m_backgroundGroupRef = (unsigned int)input;
    m_titleFont = (unsigned int)input;
    m_textFont = (unsigned int)input;
    m_subtitleRef = (unsigned int)input;
    unsigned int set = (unsigned int)input;
    if (g_pSysInterface->m_sound && set)
    {
        m_enter = FindSoundSetMember(set, "OSD_Enter*");
        m_exit = FindSoundSetMember(set, "OSD_Exit*");
        m_cursor = FindSoundSetMember(set, "OSD_Cursor*");
    }
}

static inline void HideInventoryButtons(const CGuiMain* gui, bool hide)
{
    ZWINGROUP* buttons = static_cast<ZWINGROUP*>(
        g_pSysInterface->m_engine->GeomRefToPtr(gui->m_buttonsRef));
    if (buttons)
        buttons->HideRecursive(hide);
}

void CGuiMain::Init2()
{
    m_hitman = (REF)ReadSceneCom("HitmanGround");
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_CONNECTCUI", 222),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    if (!m_hitman)
    {
        unsigned int refs[] = { m_itemListRef, m_weaponsList, 0 };
        for (unsigned int i = 0; refs[i]; ++i)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(refs[i]);
            if (geom)
                geom->Hide(true);
        }
    }
    HideInventoryButtons(this, true);
    InitInventoryDetails(m_details, this, m_titleFont, m_textFont, false);
    m_geom->GetSystem()->SetClearScreen(false);
    m_geom->GetSystem()->SetShowMouse(false);
    if (m_subtitleRef)
    {
        m_subtitle = static_cast<ZLINEOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_subtitleRef));
        if (m_subtitle)
        {
            m_outline = FindSubtitleOutline(m_subtitle);
            m_subtitle->SetAlignment(WindowAlign::Left | WindowAlign::Bottom);
            m_outline->SetAlignment(WindowAlign::Left | WindowAlign::Bottom);
            m_subtitle->m_lineSpacing = -6;
            m_outline->m_lineSpacing = -12;
        }
    }
    m_disableCount = 0;
    LoadInit();
    AllignDisplays();
    if (m_actionList)
        m_actionList->Open(false);
    m_backBlack->Hide(true);
    m_backBlack->SetColor(0u);
    unsigned int osd = ReadSceneCom("ObjectDrawOSD");
    m_osd = static_cast<ZOnScreenDisplay*>(g_pSysInterface->m_engine->GeomRefToPtr(osd));
    m_camera = GetSystem()->GetCamera();
    m_camera->DeactivateCam();
    if (g_pSysInterface->m_useGameController)
    {
        REFTAB* cameras = g_pSysInterface->m_currentRender->GetCameraList();
        if (cameras)
        {
            RefRun run;
            REH2_FOR_EACH_REF(cameras, run, ref)
            {
                ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                if (camera && strstr(objectName(camera), "Mouse"))
                {
                    camera->DeactivateCam();
                    break;
                }
            }
        }
    }
}

void CGuiMain::End()
{
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_DISCONNECTCUI", 304),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
    g_pSysInterface->m_actions->RemoveActionMap("GeneralActions");
    g_pSysInterface->m_actions->RemoveActionMap("ActionSelectionClosed");
    g_pSysInterface->m_actions->RemoveActionMap("PickupSelectionOpen");
    g_pSysInterface->m_actions->RemoveActionMap("PickupSelectionClosed");
    g_pSysInterface->m_actions->RemoveActionMap("InventorySelectionOpen");
    g_pSysInterface->m_actions->RemoveActionMap("InventorySelectionClosed");

    DeleteActions();
}

static inline void PlayPickupSound(ZHITMAN2* hitman, int line)
{
    SREF ref = hitman->PlayHMSound("*PickUpItem*");
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            sound->m_delay = 0.15f;
            sound->SetPitch((int)((g_pSysInterface->FRand(
                REH2_SOURCE_FILE, line) - 0.5f) * 40.0f));
        }
    }
}

static inline void ReadActionEntry(CCom* com, char* name, char** data)
{
    com->GetVal("strActionName", name);
    com->GetVal("pData", data);
}

static inline bool ActionListLocked(const CGuiMain* gui)
{
    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(gui->m_hitman));
    return gui->m_flags.equipmentActive || gui->m_flags.weaponsActive ||
        hitman->IsInCutsequence() || gui->m_flags.actionOpen;
}

static inline bool CanDisplayMessage(const CGuiMain* gui)
{
    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(gui->m_hitman));
    return hitman && !hitman->IsInCutsequence();
}

int CGuiMain::Command(unsigned short message, void* data)
{
    if (message == m_addOwner)
        m_owners.AddUnique((unsigned int)data);
    else if (message == m_removeOwner)
        m_owners.Remove((unsigned int)data);
    else if (message == m_ADDACTION)
    {
        if (ActionListLocked(this))
            return 0;
        CCom* com = static_cast<CCom*>(data);
        if (com && !ActionExists(com) && ValidAction(com))
        {
            char name[128];
            com->GetVal("strActionName", name);
            if (AddAction(com))
            {
                SEntry entry;
                strncpy(entry.text, name, sizeof(entry.text));
                int priority;
                com->GetVal("lPrio", &priority);
                entry.priority = (float)priority;
                float weight = 0.04f;
                char* cursor = entry.text;
                for (int i = 0; i < 10 && *cursor; ++i)
                {
                    int ch = GetNextUTC4Char(&cursor);
                    if (ch >= 'a' && ch <= 'z')
                        ch -= 'a';
                    else
                        ch -= 'A';
                    if (ch > 0)
                        entry.priority += ch * weight;
                    weight *= 0.5f;
                }
                char* ptr;
                com->GetVal("pData", &ptr);
                entry.ref = ConvPtr(ptr);
                m_actionList->AddEntry(&entry);
            }
        }
    }
    else if (message == m_REMOVEACTION)
    {
        if (ActionListLocked(this))
            return 0;
        CCom* com = static_cast<CCom*>(data);
        char name[512];
        char* ptr;
        ReadActionEntry(com, name, &ptr);
        SEntry entry;
        strncpy(entry.text, name, sizeof(entry.text));
        entry.ref = ConvPtr(ptr);
        m_actionList->RemoveEntry(&entry);
        RemoveActionFromCom(com);
    }
    else if (message == m_WRITESUBTITLE)
    {
        if (CanDisplayMessage(this) && !(unsigned int)ReadSceneCom("HitmanDisabled"))
        {
            if (!data)
                WriteSubTitle(0);
            if (m_flags.subtitle)
                WriteSubTitle(static_cast<char*>(data));
            else
                m_osd->WriteSubtitle(static_cast<char*>(data));
        }
        else
            WriteSubTitle(static_cast<char*>(data));
    }
    else if (message == m_WEAPONSDISPLAYSHOW)
    {
        m_flags.displayWeapons = data != 0;
        if (m_flags.displayWeapons)
            --m_disableCount;
        else
            ++m_disableCount;
        ShowWeaponsDisplay(m_flags.displayWeapons);
        if (m_flags.equipmentActive || m_flags.weaponsActive)
            CloseInventory();
    }
    else if (message == m_SETHITPOINTS)
    {
        if (data)
            m_osd->SetHealth((int)data);
    }
    else if (message == m_DisableCUI)
    {
        if (!m_disableCount++)
        {
            HideInventoryButtons(this, true);
            HideOSD(true);
        }
    }
    else if (message == m_EnableCUI)
    {
        if (!--m_disableCount)
            HideOSD(false);
    }
    else if (message == m_SNIPERMODE)
    {
        bool enabled = data != 0;
        SniperScope(enabled);
        if (enabled)
            ++m_disableCount;
        else
            --m_disableCount;
    }
    else if (message == m_HIDEOSD)
    {
        if (data && !m_flags.statsHide)
            HideOSD(*static_cast<bool*>(data));
    }
    else if (message == m_ISOSDVISIBLE)
    {
        if (data)
            *static_cast<bool*>(data) = m_osd->IsVisible();
    }
    else if (message == m_STATSHIDEOSD)
    {
        if (data)
        {
            m_flags.statsHide = true;
            bool hide = *static_cast<bool*>(data);
            if (hide)
                HideOSD(hide);
            g_pSysInterface->m_engine->PauseScene(true);
        }
    }
    else if (message == m_GETTARGET)
        *static_cast<unsigned int*>(data) = m_hitman;
    else if (message == m_LOADSELECTEDINV)
        LoadSelectedInventory();
    else if (message == m_SAVECURRENTINV)
    {
        bool init = false;
        if (data)
            init = *static_cast<bool*>(data);
        SaveCurrentInventory(init);
        m_backgroundCamera->ActivateCam();
        m_backBlack->Hide(false);
    }
    else if (message == m_NIGHTVISIONMODE)
        NightvisionMode(data != 0);
    else if (message == m_INITSAVEINV)
    {
        CSaveInv save;
        save.Clear();
    }
    else if (message == m_FIRSTSAVEINV)
    {
        CSaveInv save;
        save.Clear();
        save.AddChooseableWeapon("GunHardballer_PICKUP");
        save.AddChooseableWeapon("CloseCombatChloroform");
        save.AddChooseableWeapon("CloseCombatKitchenKnife");
    }
    else if (message == m_LOADALLINV)
    {
        MissionInventory* tables = static_cast<MissionInventory*>(data);
        LoadAllInventory(tables->weapons, tables->ammo);
    }
    else if (message == m_DISPLAYINFO)
    {
        if (CanDisplayMessage(this))
            m_osd->DisplayInfo(static_cast<char*>(data));
    }
    else if (message == m_DISPLAYWARNING)
    {
        if (CanDisplayMessage(this))
            m_osd->DisplayWarning(static_cast<char*>(data));
    }
    else if (message == m_DISPLAYHINT)
    {
        if (CanDisplayMessage(this))
            m_osd->DisplayHint(static_cast<char*>(data));
    }
    else if (message == m_MISSIONFAILED)
    {
        m_flags.missionFailed = true;
        m_osd->MissionFailed();
    }
    else if (message == m_OSDAddOwner)
        m_osdOwner = (unsigned int)data;
    else if (message == m_DISABLEFRAMEUPD)
    {
        if (*static_cast<bool*>(data))
            Deactivate(EventType::FrameUpdate, false);
        else
            Activate(EventType::FrameUpdate);
    }
    else if (message == m_MapMenuIsOpened)
    {
        m_flags.mapOpen = data != 0;
        if (data)
        {
            HideOSD(true);
            m_camera->ActivateCam();
        }
        else
        {
            m_camera->DeactivateCam();
            HideOSD(false);
        }
    }
    else if (message == m_ShowBlack)
    {
        if (data)
        {
            m_backgroundCamera->ActivateCam();
            m_backBlack->Hide(false);
        }
        else
        {
            m_backgroundCamera->DeactivateCam();
            m_backBlack->Hide(true);
        }
    }
    else if (message == m_HideInventory)
    {
        bool hide = *static_cast<bool*>(data);
        *static_cast<bool*>(data) = (m_geom->m_pBaseGeom->Control() & BaseGeomControl::Hidden) != 0;
        ZROOM* viewer = FindItemViewer(m_geom);
        ZCAMERA* camera = 0;
        if (viewer)
            camera = FindItemCamera(viewer);
        if (hide)
        {
            m_geom->m_pBaseGeom->SetControl(BaseGeomControl::Hidden, 0);
            FindItemViewer(m_geom);
            if (camera)
                camera->DeactivateCam();
        }
        else
        {
            m_geom->m_pBaseGeom->SetControl(0, BaseGeomControl::Hidden);
            FindItemViewer(m_geom);
            if (camera)
                camera->ActivateCam();
        }
    }
    else if (message == m_DisableAS_Open)
        m_flags.disableAS = true;
    else
    {
        REFTAB32* owners = &m_owners;
        if (owners)
        {
            RefRun run;
            REH2_FOR_EACH_REF(owners, run, ref)
                m_geom->SendCommand(ref, message, data);
        }
    }
    return 0;
}

static inline void RefreshInventorySelection(CGuiMain* gui, SEntry*& selected, int line)
{
    gui->m_geom->SendCommand(gui->m_activeList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTGETSELECTED", line), &selected);
    gui->m_details.RefreshItemView(REH2_RESOLVE_ITEM(selected->ref));
}

static inline void ScrollInventory(CGuiMain* gui, SEntry*& selected, const char* action, const char* command, int line)
{
    if (!g_pSysInterface->m_useGameController)
    {
        int count = abs(g_pSysInterface->m_actions->GetActionValue(action));
        for (int i = 0; i < count; ++i)
            gui->m_geom->SendCommand(gui->m_activeList, REH2_REGISTER_MESSAGE(command, line), 0);
    }
    else
        gui->m_geom->SendCommand(gui->m_activeList, REH2_REGISTER_MESSAGE(command, line + 3), 0);
    RefreshInventorySelection(gui, selected, line + 5);
}

static inline void CloseInventoryLists(CGuiMain* gui, SEntry*& entry, SEntry*& other, int line)
{
    gui->m_geom->SendCommand(gui->m_activeList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", line), &entry);
    if (gui->m_flags.equipmentActive)
        gui->m_geom->SendCommand(gui->m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", line + 3), &other);
    else
        gui->m_geom->SendCommand(gui->m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", line + 5), &other);
}

static inline void NotifyInventoryOpened(CGuiMain* gui, bool open, int line)
{
    REF level = ReadSceneCom("LevelControl");
    gui->m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("IngameInventoryOpened", line), open ? (void*)1 : 0);
    HideInventoryButtons(gui, !open);
}

static inline void FinishInventory(CGuiMain* gui, bool restoreOSD, int line)
{
    gui->m_details.CloseItemView();
    gui->m_backBlack->Hide(true);
    gui->m_backgroundCamera->DeactivateCam();
    if (restoreOSD)
    {
        gui->m_camera->DeactivateCam();
        gui->m_osd->Show(true);
    }
    NotifyInventoryOpened(gui, false, line);
    g_pSysInterface->m_engine->PauseScene(false);
}

extern "C" void __stdcall DebugBreak();

void CGuiMain::FrameUpdate()
{
    if (m_flags.chooseInitialWeapon)
    {
        REFTAB32 items;
        m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 645), &items);
        if (items.Count())
        {
            int best = 0;
            RefRun run;
            items.RunInitNxtRef(&run);
            for (REF ref = items.RunNxtRef(&run); run._RunPtr; ref = items.RunNxtRef(&run))
            {
                ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (item->IsDerivedFrom(ZItemWeapon::TypeID))
                {
                    // Preserve the original ordering even though the lower
                    // rankings are unreachable. SLUS tests 3 then 2 as well.
                    if (best < 3)
                    {
                        const char* name = objectName(item);
                        // objectName always supplies a fallback. VC6 eliminates this
                        // invariant check and keeps the selected name in ESI.
                        if (!name)
                            DebugBreak();
                        if (stristr(name, "Silenced"))
                        {
                            m_heldItem = ref;
                            break;
                        }
                    }
                    else if (best < 2)
                    {
                        if (!memicmp(objectName(item), "Gun", 3))
                        {
                            m_heldItem = ref;
                            best = 2;
                        }
                    }
                    else if (best < 1)
                    {
                        m_heldItem = ref;
                        best = 1;
                    }
                }
            }
        }
        m_flags.chooseInitialWeapon = false;
    }
    if (m_osdOwner && (g_pSysInterface->m_actions->CheckAction(m_actOSDCancel, 0) ||
        g_pSysInterface->m_actions->CheckAction("DropCutSequence", 0) ||
        g_pSysInterface->m_actions->CheckAction("DropCutSequence2", 0) ||
        g_pSysInterface->m_actions->CheckAction("DropCutSequence3", 0)))
        m_geom->SendCommand(m_osdOwner, m_OSDCancel, 0);

    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (!m_flags.cutscene && hitman && hitman->IsInCutsequence())
    {
        m_osd->DisableInfos(true);
        m_flags.cutscene = true;
        HideOSD(true);
    }
    else if (m_flags.cutscene && hitman && !hitman->IsInCutsequence())
    {
        m_flags.cutscene = false;
        TIMETYPE now = g_pSysInterface->m_actTime;
        now.secs += TIMETYPE::FromSeconds(0.15f).secs;
        m_restoreOsdAt = now;
        if (*m_weaponType)
        {
            UseItemIfAvailable(m_weaponType, true);
            *m_weaponType = 0;
        }
    }
    if (m_restoreOsdAt.secs > 0 && m_restoreOsdAt.secs < g_pSysInterface->m_actTime.secs &&
        !hitman->IsInCutsequence() && !m_flags.statsHide)
    {
        m_osd->DisableInfos(false);
        m_flags.cutscene = false;
        m_restoreOsdAt = TIMETYPE();
        HideOSD(false);
    }
    if (g_pSysInterface->m_actions->CheckAction(m_actBinoculars, 0) && hitman &&
        !hitman->IsInCutsequence())
        UseItemIfAvailable("Binoculars", false);
    if (m_player && static_cast<ZHITMAN2*>(m_player)->IsScopeMode() && (m_flags.equipmentActive ||
        m_flags.weaponsActive))
    {
        g_pSysInterface->m_actions->DeActivateMap("InventorySelectionOpen");
        MakeISActionsExclusive(false);
        CloseInventory();
        m_camera->DeactivateCam();
        m_osd->Show(true);
    }
    if (m_disableCount || m_flags.statsHide || !hitman || hitman->IsInCutsequence())
        return;
    if (!m_flags.actionOpen && !m_flags.equipmentActive && !m_flags.weaponsActive &&
        !m_flags.quickOpen && !m_flags.mapOpen &&
        g_pSysInterface->m_actions->CheckAction(m_actDropItem, 0) &&
        static_cast<ZHITMAN2*>(m_player)->MayDropItem(0))
    {
        if (bool(static_cast<ZHITMAN2*>(m_player)->IsDraggingBody()))
            static_cast<ZHITMAN2*>(m_player)->DragBody(0);
        else
            DropItemInHand();
    }
    ZHITMAN2* target = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (target && target->IsDerivedFrom(ZHITMAN2::TypeID) && !target->CheckActionQueue(-1) && !m_flags.actionOpen &&
        !m_flags.equipmentActive && !m_flags.weaponsActive && !m_flags.quickOpen &&
        !m_flags.mapOpen)
    {
        if (g_pSysInterface->m_actions->CheckAction(m_actPistols, 0))
            ToggleWeapon("Gun");
        else if (g_pSysInterface->m_actions->CheckAction(m_actCloseCombat, 0))
            ToggleWeapon("CloseCombat");
        else if (g_pSysInterface->m_actions->CheckAction(m_actSMG, 0))
            ToggleWeapon("Smg");
        else if (g_pSysInterface->m_actions->CheckAction(m_actRifles, 0))
            ToggleWeapon("Rifle");
        else if (g_pSysInterface->m_actions->CheckAction(m_actNightvision, 0))
            UseItemIfAvailable("Nightvision", false);
        else if (g_pSysInterface->m_actions->CheckAction(m_actLockpick, 0))
            UseItemIfAvailable("Lockpick", false);
    }
    if (m_flags.quickOpen)
    {
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectNext, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actSelectBackward, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actKeyArrowDown, 0))
            m_quickInventory->SelectNext();
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectPrev, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actSelectForward, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actKeyArrowUp, 0))
            m_quickInventory->SelectPrev();
        if (!g_pSysInterface->m_actions->CheckAction(m_actQI_OpenQuickInv, 0))
        {
            g_pSysInterface->m_actions->DeActivateMap("QuickInvOpen");
            MakeQIActionsExclusive(false);
            m_flags.quickOpen = false;
            CloseQuickInv();
            m_osd->AmmoHideName(false);
        }
    }
    else if (m_flags.actionOpen)
    {
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectNext, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actSelectBackward, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actKeyArrowDown, 0))
            m_actionList->SelectNext();
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectPrev, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actSelectForward, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actKeyArrowUp, 0))
            m_actionList->SelectPrev();
        if (!g_pSysInterface->m_actions->CheckAction(m_actAS_OpenSelection, 0))
        {
            m_flags.disableAS = false;
            MakeASActionsExclusive(false);
            m_actionList->ToggleHighlight();
            CloseActionSelection();
        }
    }
    else if (!m_flags.equipmentActive && !m_flags.weaponsActive)
    {
        if (g_pSysInterface->m_useGameController && m_flags.mapOpen)
        {
            if (g_pSysInterface->m_actions->CheckAction(m_actMapMenu, 0))
            {
                GetSystem()->PopWindow();
                CloseMapMenu();
            }
        }
        else if (g_pSysInterface->m_useGameController &&
            g_pSysInterface->m_actions->CheckAction(m_actMapMenu, 0) && !m_flags.missionFailed)
            OpenMapMenu();
        else if (g_pSysInterface->m_actions->CheckAction(m_actQI_OpenQuickInv, 0))
        {
            if (!static_cast<ZHITMAN2*>(
                g_pSysInterface->m_engine->GeomRefToPtr(m_hitman))->CheckActionQueue(-1))
            {
                g_pSysInterface->m_actions->ActivateMap("QuickInvOpen");
                MakeQIActionsExclusive(true);
                m_flags.quickOpen = true;
                m_osd->AmmoHideName(true);
                OpenQuickInv();
            }
        }
        else if (g_pSysInterface->m_actions->CheckAction(m_actAS_OpenSelection, 0))
        {
            if (!m_flags.disableAS && target && !target->CheckActionQueue(-1))
            {
                m_flags.actionOpen = true;
                m_actionList->ToggleHighlight();
                MakeASActionsExclusive(true);
            }
        }
        else
        {
            m_flags.disableAS = false;
            if (!m_flags.mapMenu &&
                g_pSysInterface->m_actions->CheckAction(m_actIS_OpenSelection, 0))
            {
                if (!static_cast<ZHITMAN2*>(
                    g_pSysInterface->m_engine->GeomRefToPtr(m_hitman))->CheckActionQueue(-1) && UpdateInventory())
                {
                    MakeISActionsExclusive(true);
                    g_pSysInterface->m_actions->ActivateMap("InventorySelectionOpen");
                    HideOSD(true);
                    m_osd->Show(false);
                    m_camera->ActivateCam();
                    OpenInventory();
                }
            }
            else if (!m_flags.mapOpen)
                m_flags.mapMenu = false;
        }
    }
    else
    {
        SEntry* selected = 0;

        if (g_pSysInterface->m_actions->CheckAction(m_actSelectNext, 0))
            ScrollInventory(this, selected, "SelectNext", "MSG_SCROLLLISTUP", 878);
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectBackward, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actKeyArrowDown, 0))
        {
            m_geom->SendCommand(m_activeList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTUP", 889), 0);
            RefreshInventorySelection(this, selected, 890);
        }
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectPrev, 0))
            ScrollInventory(this, selected, "SelectPrev", "MSG_SCROLLLISTDOWN", 899);
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectForward, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actKeyArrowUp, 0))
        {
            m_geom->SendCommand(m_activeList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTDOWN", 910), 0);
            RefreshInventorySelection(this, selected, 911);
        }
        if (g_pSysInterface->m_actions->CheckAction(m_actSelectRight, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actSelectLeft, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actIS_Toggle, 0))
        {
            SwapActive();
            RefreshInventorySelection(this, selected, 918);
        }
        if (g_pSysInterface->m_actions->CheckAction(m_actIS_Equip, 0))
        {
            g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_exit);
            SEntry* entry;
            SEntry* other;
            CloseInventoryLists(this, entry, other, 925);
            g_pSysInterface->m_actions->DeActivateMap("InventorySelectionOpen");
            MakeISActionsExclusive(false);
            if (entry)
            {
                CCom com;
                com.SetVal("lItemType", 1);
                REFTAB32 items;
                items.Add(entry->ref);
                com.SetVal("lItems", (int)&items);
                m_flags.equipmentActive = false;
                m_flags.weaponsActive = false;
                bool equip = true;
                if (!strcmp(entry->text, "Nothing"))
                {
                    items.Clear();
                    items.Add(g_pSysInterface->m_engine->GeomPtrToRef((ZGEOM*)0));
                    com.SetVal("lItems", (int)&items);
                }
                else
                {
                    ZItem* item = REH2_RESOLVE_ITEM(entry->ref);
                    ZItemTemplate* type = item->GetItemTemplate();
                    if (!stricmp(objectName(type), "Binoculars"))
                    {
                        item->SetState(IS_ACTIVATE, 0);
                        EquipBinoculars(item);
                        equip = false;
                    }
                    else if (!strcmp(objectName(type), "NightvisionGoggles"))
                    {
                        EquipNightvisionScope();
                        equip = false;
                    }
                    else if (strstr(objectName(type), "Hardballer"))
                        FillWeapon(item, true);
                }
                if (equip)
                    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_USEITEM", 975), &com);
                HideOSD(false);
            }
            FinishInventory(this, true, 986);
        }
        if (g_pSysInterface->m_actions->CheckAction(m_actIS_DropItem, 0))
        {
            g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_exit);
            SEntry* entry;
            SEntry* other;
            CloseInventoryLists(this, entry, other, 997);
            m_flags.equipmentActive = false;
            m_flags.weaponsActive = false;
            g_pSysInterface->m_actions->DeActivateMap("InventorySelectionOpen");
            if (entry)
            {
                MYSTR name;
                ZItem* item = REH2_RESOLVE_ITEM(entry->ref);
                if (item)
                {
                    ZHITMAN2* owner = static_cast<ZHITMAN2*>(
                        g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
                    name = objectName(item->GetItemTemplate());
                    if (strcmp(entry->text, "Nothing") && owner->MayDropItem(name))
                    {
                        if (stricmp(name, "GunHardballer_PICKUP") &&
                            stricmp(name, "GunHardballerSilenced_PICKUP"))
                        {
                            unsigned int ref = entry->ref;
                            CCom com;
                            com.SetVal("rItem", 0);
                            REFTAB32 items;
                            items.Clear();
                            items.Add(ref);
                            com.SetVal("lItems", (int)&items);
                            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_USEITEM", 1059), &com);
                            m_geom->SendCommand(m_hitman, m_DROPITEM, &com);
                        }
                        else
                        {
                            REF held = HasWeaponInHands();
                            if (held)
                            {
                                ZGEOM* weapon = g_pSysInterface->m_engine->GeomRefToPtr(held);
                                if (weapon && (!strcmp(objectName(weapon), "GunHardballerSilenced") ||
                                    !strcmp(objectName(weapon), "GunHardballer")))
                                {
                                    if ((!strcmp(objectName(weapon), "GunHardballerSilenced") &&
                                        !strcmp(name, "GunHardballerSilenced_PICKUP")) ||
                                        (!strcmp(objectName(weapon), "GunHardballer") &&
                                            !strcmp(name, "GunHardballer_PICKUP")))
                                        owner->DualWeaponsDrop();
                                    else
                                    {
                                        owner->DualWeaponsUnEquip();
                                        owner->DualWeaponsDropFromInventory(entry->ref);
                                    }
                                }
                            }
                            else
                                owner->DualWeaponsDropFromInventory(entry->ref);
                        }
                    }
                }
                HideOSD(false);
            }
            g_pSysInterface->m_actions->DeActivateMap("InventorySelectionOpen");
            MakeISActionsExclusive(false);
            FinishInventory(this, true, 1075);
        }
        if (g_pSysInterface->m_actions->CheckAction(m_actIS_CloseSelection, 0) ||
            g_pSysInterface->m_actions->CheckAction(m_actIS_CloseSelection2, 0))
        {
            CloseInventory();
            m_camera->DeactivateCam();
            m_osd->Show(true);
        }
    }
    if (!m_flags.actionOpen)
        UpdateActionList();
    m_details.UpdateItemView();
}

void CGuiMain::CloseInventory()
{
    g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_exit);
    g_pSysInterface->m_actions->DeActivateMap("InventorySelectionOpen");
    MakeISActionsExclusive(false);
    SEntry* selected;
    m_geom->SendCommand(m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", 1202), &selected);
    m_geom->SendCommand(m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", 1203), &selected);
    m_flags.equipmentActive = false;
    m_flags.weaponsActive = false;
    HideOSD(false);

    ZLNKWHANDS* hitman = static_cast<ZLNKWHANDS*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman)
    {
        ZItem* item = hitman->GetRHandItem();
        if (!item)
            item = hitman->GetLHandItem();
        if (item && item->IsDerivedFrom(ZItemWeapon::TypeID) && !m_flags.skipAmmo)
            UpdateWeaponDisplay(item);
        else if (item && !m_flags.skipAmmo)
        {
            UpdateWeaponDisplay(0);
            UpdateWeaponDisplay(item);
        }
    }

    m_flags.skipAmmo = false;
    FinishInventory(this, false, 1235);
}

static inline bool MatchesActionName(const SUserAction* action, const char* name)
{
    return !stricmp(name, action->name);
}

static inline void RemoveSelectedAction(CGuiMain* gui, const SEntry* selected, SUserAction* action, SEntry& entry)
{
    strncpy(entry.text, selected->text, sizeof(entry.text));
    entry.ref = selected->ref;
    gui->m_actionList->RemoveEntry(&entry);
    gui->RemoveAction(action);
}

void CGuiMain::CloseActionSelection()
{
    SEntry* selected = m_actionList->GetSelected();
    if (selected)
    {
        SUserAction* user;
        bool found = false;
        for (unsigned int i = 0; i != m_actions.count; ++i)
        {
            user = &m_actions.entries[i];
            if (MatchesActionName(user, selected->text) && selected->ref == user->dataRef)
            {
                found = true;
                break;
            }
        }
        if (found)
        {
            m_actionList->FocusNum(0);
            bool operate = true;
            CAction* action = static_cast<CAction*>(ResolveReference(user->dataRef));
            if (action)
            {
                if (action->GetType() == ACTION_TYPE_PICKUP)
                {
                    ZItem* item = static_cast<ZItem*>(action->m_geom);
                    if (!item->IsDerivedFrom(ZItem::TypeID))
                        item = REH2_RESOLVE_ITEM(action->m_id);
                    if (item->IsDerivedFrom(ZItemWeapon::TypeID))
                    {
                        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
                        REFTAB* items;
                        m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST2", 1284), &items);
                        const char* name = objectName(weapon->GetItemTemplate());
                        if (items)
                        {
                            RefRun run;
                            REH2_FOR_EACH_REF(items, run, ref)
                            {
                                ZItem* current = REH2_RESOLVE_ITEM(ref);
                                ZItemTemplateWeapon* type = static_cast<ZItemTemplateWeapon*>(current->GetItemTemplate());
                                if (strcmp(name, objectName(type)))
                                    continue;

                                if (!type->CanHaveMagazines())
                                {
                                    operate = false;
                                    break;
                                }
                                int count = weapon->GetProjectilesPerMagazine();
                                ZItemTemplateAmmo* ammoType = weapon->GetAmmoTemplate();
                                unsigned int hitmanRef = ReadSceneCom("HitmanGround");
                                ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(hitmanRef));
                                ZItemAmmo* ammo = hitman->GetInventoryAmmoFor(weapon);
                                if (count)
                                {
                                    if (CanPickupAmmo(ammoType))
                                    {
                                        if (!ammo)
                                        {
                                            ZGROUP* weapons = WeaponsGroup();
                                            if (weapons)
                                            {
                                                ZGEOM* geom = weapons->FindGeom(objectName(ammoType), 0);
                                                if (geom)
                                                {
                                                    REF id = g_pSysInterface->m_engine->GeomPtrToRef(geom);
                                                    if (id)
                                                    {
                                                        unsigned short message = REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 1333);
                                                        m_geom->SendCommand(hitmanRef, message, (void*)id);
                                                        ammo = hitman->GetInventoryAmmoFor(weapon);
                                                    }
                                                }
                                            }
                                        }
                                        if (ammo)
                                        {
                                            PlayPickupSound(hitman, 1352);
                                            ammo->AddNrProjectiles(count);
                                            hitman->InvalidateAmmoCount();
                                        }
                                        else ModuleDebugBreak();
                                    }
                                    else
                                    {
                                        operate = false;
                                        break;
                                    }
                                }
                                m_osd->AmmoUpdateSpare();
                                operate = false;
                                item->RemoveItemFromOwner();
                                item->Hide(true);
                                item->MakeInactive();
                                SEntry entry;
                                RemoveSelectedAction(this, selected, user, entry);
                                break;
                            }
                        }
                    }
                    else if (item->IsDerivedFrom(ZItemAmmo::TypeID))
                    {
                        ZItemAmmo* ammo = static_cast<ZItemAmmo*>(item);
                        ZItemTemplateAmmo* ammoType = static_cast<ZItemTemplateAmmo*>(ammo->GetItemTemplate());
                        if (CanPickupAmmo(ammoType))
                        {
                            REFTAB32 items;
                            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 1403), &items);
                            operate = false;
                            ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
                            PlayPickupSound(hitman, 1421);
                            bool merged = false;
                            RefRun run;
                            REH2_FOR_EACH_REF(&items, run, ref)
                            {
                                ZItemAmmo* current = static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                                ZItemTemplate* type = current->GetItemTemplate();
                                if (!strcmp(objectName(type), objectName(ammoType)))
                                {
                                    current->AddNrProjectiles(ammo->GetNrProjectiles());
                                    ammo->SetItemOwner(0, 0, true);
                                    ammo->Hide(true);
                                    ammo->MakeInactive();
                                    merged = true;
                                    break;
                                }
                            }
                            if (!merged)
                            {
                                ammo->SetState(IS_HIDE, 0);
                                ammo->SetItemOwner(m_hitman, 0, true);
                            }
                            if (m_osd->AmmoActive())
                                static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman))->InvalidateAmmoCount();
                        }
                        else
                            operate = false;
                        SEntry entry;
                        RemoveSelectedAction(this, selected, user, entry);
                    }
                }
            }
            else
                operate = false;
            CCom com;
            com.SetVal("strActionName", user->name);
            com.SetVal("lType", user->type, CCOM_TYPE_INT32);
            com.SetVal("pData", static_cast<char*>(ResolveReference(user->dataRef)), CCOM_TYPE_PTR);
            if (operate && action && action->InRange(m_player))
            {
                m_flags.skipRefill = true;
                m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_OPERATEOBJECT", 1487), &action);
            }
        }
    }
    m_flags.actionOpen = false;
}

void CGuiMain::UpdateActionList()
{
    SUserAction actions[32];
    ZGEOM* player = g_pSysInterface->m_engine->GeomRefToPtr(m_hitman);
    unsigned int count = 0;
    for (unsigned int i = 0; i != m_actions.count; ++i)
    {
        SUserAction* user = &m_actions.entries[i];
        CAction* action = static_cast<CAction*>(ResolveReference(user->dataRef));
        if (action && !strcmp(user->name, action->GetName()))
        {
            if (!action->InRange(player))
            {
                SEntry entry;
                strcpy(entry.text, user->name);
                entry.ref = user->dataRef;
                if (*entry.text)
                    m_actionList->RemoveEntry(&entry);
                actions[count++] = *user;
            }
        }
        else
        {
            SEntry entry;
            strcpy(entry.text, user->name);
            entry.ref = user->dataRef;
            m_actions.RemoveAt(i--);
            m_actionList->RemoveEntry(&entry);
        }
    }
    for (unsigned int n = 0; n != count; ++n)
        RemoveAction(&actions[n]);
}

bool CGuiMain::AddAction(CCom* com)
{
    if (com)
    {
        char name[128];
        int type;
        char* data;
        com->GetVal("strActionName", name);
        com->GetVal("lType", &type);
        com->GetVal("pData", &data);
        unsigned int ref = ConvPtr(data);
        if (!strcmp(name, ""))
            return false;
        for (unsigned int i = 0; i != m_actions.count; ++i)
        {
            if (MatchesActionName(&m_actions.entries[i], name) && ref == m_actions.entries[i].dataRef)
                return false;
        }
        int notify, priority, message;
        com->GetVal("rNotifyGeom", &notify);
        com->GetVal("lType", &type);
        com->GetVal("lPrio", &priority);
        com->GetVal("msgMessage", &message);
        com->GetVal("pData", &data);
        ConvPtr(data);
        AddAction(name, type, priority, notify, message, data);
        return true;
    }
    return false;
}

bool CGuiMain::ActionExists(CCom* com)
{
    char name[64];
    char* data;
    ReadActionEntry(com, name, &data);
    ConvPtr(data);
    for (unsigned int i = 0; i != m_actions.count; ++i)
        if (MatchesActionName(&m_actions.entries[i], name))
            return true;
    return false;
}

bool CGuiMain::ValidAction(CCom* com)
{
    if (!com)
        return true;
    char* data;
    com->GetVal("pData", &data);
    CAction* action = reinterpret_cast<CAction*>(data);
    if (!action || action->GetType() != ACTION_TYPE_PICKUP)
        return true;
    ZItem* item = static_cast<ZItem*>(action->m_geom);
    if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
        return true;
    ZItemTemplateWeapon* weapon = static_cast<ZItemTemplateWeapon*>(item->GetItemTemplate());
    if (!weapon || weapon->GetItemSize() != ZItemTemplate::Large)
        return true;
    REF left = HasWeaponInLHand();
    if (left)
    {
        ZItem* current = REH2_RESOLVE_ITEM(left);
        if (!weapon->CanFireProjectiles() && !strcmp(objectName(weapon), objectName(current->GetItemTemplate())))
            return false;
    }
    REF right = HasWeaponInRHand();
    if (right)
    {
        ZItem* current = REH2_RESOLVE_ITEM(right);
        if (!weapon->CanFireProjectiles() && !strcmp(objectName(weapon), objectName(current->GetItemTemplate())))
            return false;
    }
    return true;
}

void CGuiMain::AddAction(const char* name, int type, int priority, REF notifyGeom, unsigned short message, char* data)
{
    SUserAction action;
    action.type = type;
    action.priority = priority;
    action.notifyGeom = notifyGeom;
    action.message = message;
    action.dataRef = ConvPtr(data);
    strncpy(action.name, name, sizeof(action.name));
    m_actions.Add(action);
}

inline bool CGuiMain::RemoveAction(int type)
{
    bool unchanged = true;
    for (unsigned int i = 0; i != m_actions.count; ++i)
    {
        if (m_actions.entries[i].type == type)
        {
            m_actions.RemoveAt(i);
            --i;
            unchanged = false;
        }
    }
    return unchanged;
}

void CGuiMain::RemoveAction(SUserAction* action)
{
    RemoveAction(action->name, static_cast<char*>(ResolveReference(action->dataRef)), action->type);
}

void CGuiMain::RemoveActionFromCom(CCom* com)
{
    char name[1024];
    char* data;
    int type;
    ReadActionEntry(com, name, &data);
    if (!com->GetVal("lType", &type))
        ModuleDebugBreak();
    RemoveAction(name, data, type);
}

void CGuiMain::RemoveAction(char* name, char* data, int)
{
    unsigned int ref = ConvPtr(data);
    for (unsigned int i = 0; i != m_actions.count; ++i)
    {
        if (MatchesActionName(&m_actions.entries[i], name) && m_actions.entries[i].dataRef == ref)
        {
            m_actions.RemoveAt(i);
            return;
        }
    }
}

void CGuiMain::DeleteActions()
{
    m_actions.Clear();
}

void CGuiMain::MakeASActionsExclusive(bool value)
{
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectNext", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectPrev", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectForward", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectBackward", value);
    m_flags.asExclusive = value;
}

void CGuiMain::MakeISActionsExclusive(bool value)
{
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectNext", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectPrev", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectForward", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectBackward", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectRight", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectLeft", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("IS_DropItem", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("IS_Equip", value);
    m_flags.isExclusive = value;
}

void CGuiMain::MakeQIActionsExclusive(bool value)
{
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectNext", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectPrev", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectForward", value);
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("SelectBackward", value);
    m_flags.qiExclusive = value;
}

void CGuiMain::OpenQuickInv()
{
    m_osd->ShowAmmo(false);
    ZItem* held = REH2_RESOLVE_ITEM(m_heldItem);
    unsigned int count = 0;
    REFTAB32 items;
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 1789), &items);
    m_quickInventory->Clear();
    m_quickInventory->Open(true);
    if (items.Count())
    {
        SEntry entry;
        RefRun run;
        REH2_FOR_EACH_REF(&items, run, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (!item || item->IsDerivedFrom(ZItemAmmo::TypeID))
                continue;
            const char* name = objectName(item->GetItemTemplate());
            if (!strcmp("GunHardballer", name) || !strcmp("GunHardballerSilenced", name))
                continue;
            ++count;
            MYSTR label;
            entry.ref = ref;
            entry.priority = 0;
            if (name && strlen(name))
            {
                label = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/ShortNames", name);
                strncpy(entry.text, label, sizeof(entry.text));
            }
            m_quickInventory->AddEntry(&entry);
        }
        if (count)
        {
            entry.ref = 0;
            entry.priority = 1000;
            MYSTR cancel = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface/", "Cancel");
            strncpy(entry.text, cancel, sizeof(entry.text));
            m_quickInventory->AddEntry(&entry);
            if (HasItemInRHand())
            {
                if (!m_flags.dualWeapon)
                    m_heldItem = HasItemInRHand();
                else
                {
                    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
                    m_heldItem = g_pSysInterface->m_engine->GeomPtrToRef(hitman->GetDualWeapon());
                }
                entry.ref = 0;
                entry.priority = 980;
                MYSTR holster = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions/", "Holster");
                strncpy(entry.text, holster, sizeof(entry.text));
                m_quickInventory->AddEntry(&entry);
                m_quickInventory->SetAbs(&entry);
            }
            else if (held)
            {
                const char* name = objectName(held->GetItemTemplate());
                MYSTR label;
                entry.ref = m_heldItem;
                entry.priority = 0;
                if (name && strlen(name))
                {
                    label = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/ShortNames", name);
                    strncpy(entry.text, label, sizeof(entry.text));
                }
                m_quickInventory->SetAbs(&entry);
            }
            m_quickInventory->Highlight(true);
        }
    }
}

void CGuiMain::CloseQuickInv()
{
    m_osd->ShowAmmo(true);
    CCom com;
    com.SetVal("lItemType", 1);
    REFTAB32 items;
    SEntry* selected = m_quickInventory->Close();
    if (selected)
    {
        MYSTR holster = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions/", "Holster");
        MYSTR name;
        MYSTR label;
        if (g_pSysInterface->m_engine->GeomRefToPtr(selected->ref))
        {
            ZItem* item = REH2_RESOLVE_ITEM(selected->ref);
            if (item)
            {
                items.Add(selected->ref);
                com.SetVal("lItems", (int)&items);
                ZItemTemplate* type = item->GetItemTemplate();
                if (!stricmp(objectName(type), "Binoculars"))
                {
                    item->SetState(IS_ACTIVATE, 0);
                    EquipBinoculars(item);
                }
                else if (strstr(objectName(type), "Hardballer"))
                    FillWeapon(item, true);
            }
        }
        else if (!strcmp(selected->text, holster))
        {
            items.Clear();
            items.Add(g_pSysInterface->m_engine->GeomPtrToRef((ZGEOM*)0));
            items.Add(g_pSysInterface->m_engine->GeomPtrToRef((ZGEOM*)0));
            com.SetVal("lItems", (int)&items);
        }
        else
            return;
        m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_USEITEM", 1912), &com);
    }
}

REF CGuiMain::HasItemInHands()
{
    ZLNKWHANDS* hitman = static_cast<ZLNKWHANDS*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman && hitman->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        REF right = g_pSysInterface->m_engine->GeomPtrToRef(hitman->GetRHandItem());
        if (right)
            return right;
        REF left = g_pSysInterface->m_engine->GeomPtrToRef(hitman->GetLHandItem());
        if (left)
            return left;
    }
    return 0;
}

REF CGuiMain::HasItemInRHand()
{
    ZLNKWHANDS* hitman = static_cast<ZLNKWHANDS*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman && hitman->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        REF right = g_pSysInterface->m_engine->GeomPtrToRef(hitman->GetRHandItem());
        if (right)
            return right;
    }
    return 0;
}

REF CGuiMain::HasItemInLHand()
{
    ZLNKWHANDS* hitman = static_cast<ZLNKWHANDS*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman && hitman->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        REF left = g_pSysInterface->m_engine->GeomPtrToRef(hitman->GetLHandItem());
        if (left)
            return left;
    }
    return 0;
}

REF CGuiMain::HasWeaponInHands()
{
    REF ref = HasItemInHands();
    if (ref && g_pSysInterface->m_engine->GeomRefToPtr(ref)->IsDerivedFrom(ZItemWeapon::TypeID))
        return ref;
    return 0;
}

REF CGuiMain::HasWeaponInLHand()
{
    REF ref = HasItemInLHand();
    if (ref && g_pSysInterface->m_engine->GeomRefToPtr(ref)->IsDerivedFrom(ZItemWeapon::TypeID))
        return ref;
    return 0;
}

REF CGuiMain::HasWeaponInRHand()
{
    REF ref = HasItemInRHand();
    if (ref && g_pSysInterface->m_engine->GeomRefToPtr(ref)->IsDerivedFrom(ZItemWeapon::TypeID))
        return ref;
    return 0;
}

REF CGuiMain::HasItem(const char* name, bool exact)
{
    REFTAB32 items;
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 2005), &items);
    RefRun run;
    REH2_FOR_EACH_REF(&items, run, ref)
    {
        ZItem* item = REH2_RESOLVE_ITEM(ref);
        if (item)
        {
            const char* type = objectName(item->GetItemTemplate());
            if (exact)
            {
                if (!stricmp(type, name))
                    return ref;
            }
            else if (stristr(type, name))
                return ref;
        }
    }
    return 0;
}

void CGuiMain::UseItemIfAvailable(const char* name, bool)
{
    REF ref = HasItem(name, false);
    if (ref && ref != HasItemInHands())
    {
        ZItem* item = REH2_RESOLVE_ITEM(ref);
        CCom com;
        com.SetVal("lItemType", 1);
        REFTAB32 items;
        items.Add(ref);
        com.SetVal("lItems", (int)&items);
        if (!strcmp(name, "Binoculars"))
            EquipBinoculars(item);
        else if (!strcmp(name, "Nightvision"))
            EquipNightvisionScope();
        else
            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_USEITEM", 2044), &com);
    }
}

void CGuiMain::EquipBinoculars(ZItem*)
{
    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman->IsDerivedFrom(ZHITMAN2::TypeID))
        hitman->ToggleBinoculars();
}

void CGuiMain::EquipNightvisionScope()
{
    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman->IsDerivedFrom(ZHITMAN2::TypeID))
        hitman->ToggleNightvisionGoggles();
}

void CGuiMain::ToggleWeapon(const char* type)
{
    MYSTR name;
    REFTAB32 items;
    REFTAB32 matches;
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 2069), &items);
    int slot = 0;
    RefRun run;
    REH2_FOR_EACH_REF(&items, run, ref)
    {
        ZItem* item = REH2_RESOLVE_ITEM(ref);
        if (item)
        {
            ZItemTemplate* itemType = item->GetItemTemplate();
            if (item->IsDerivedFrom(ZItemWeapon::TypeID))
            {
                MYSTR pattern;
                g_pSysInterface->BeforeFormat()->SPrintF(pattern, "%s*", type);
                if (!striwcmp(objectName(itemType), pattern))
                    matches.Add(ref);
            }
        }
    }
    int count = matches.Count();
    if (count)
    {
        if (!strcmp("Gun", type))
            slot = 0;
        else if (!strcmp("CloseCombat", type))
            slot = 1;
        else if (!strcmp("SMG", type))
            slot = 2;
        else if (!strcmp("Riffle", type))
            slot = 3;

        if (count == 1)
        {
            REF weapon = matches.GetRefNr(0);
            if (weapon != HasItemInHands())
            {
                ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(weapon);
                CCom com;
                com.SetVal("lItemType", 1);
                REFTAB32 selected;
                selected.Add(weapon);
                com.SetVal("lItems", (int)&selected);
                m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_USEITEM", 2117), &com);
            }
        }
        else
        {
            int index = 0;
            bool found = false;
            RefRun scan;
            REH2_FOR_EACH_REF(&matches, scan, weapon)
            {
                if (m_lastWeapon[slot] == weapon)
                {
                    found = true;
                    break;
                }
                ++index;
            }
            if (++index >= count || !found)
                index = 0;
            REF selectedRef = matches.GetRefNr(index);
            m_lastWeapon[slot] = selectedRef;
            ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(selectedRef);
            CCom com;
            com.SetVal("lItemType", 1);
            REFTAB32 selected;
            selected.Add(selectedRef);
            com.SetVal("lItems", (int)&selected);
            m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_USEITEM", 2143), &com);
        }
    }
}

void CGuiMain::FillWeapon(ZGEOM* geom, bool dual)
{
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(geom);
    ZItemTemplateWeapon* type = static_cast<ZItemTemplateWeapon*>(weapon->GetItemTemplate());
    if (weapon->GetAmmoTemplate() && type && type->CanHaveMagazines())
    {
        int capacity = weapon->GetProjectilesPerMagazine();
        int loaded = weapon->GetProjectilesInMagazine();
        int needed = capacity - loaded;
        ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
        if (!m_flags.skipRefill)
        {
            ZItemAmmo* ammo = hitman->GetInventoryAmmoFor(weapon);
            if (ammo && needed > 0)
            {
                if (ammo->GetNrProjectiles() < needed)
                {
                    needed = ammo->GetNrProjectiles();
                    if (dual && needed < 2)
                        needed = 0;
                }
                if (needed)
                {
                    ammo->SubNrProjectiles(needed);
                    weapon->SetProjectilesInMagazine(loaded + needed);
                }
            }
        }
        hitman->InvalidateAmmoCount();
        weapon->SetBulletInChamber(true);
    }
}

void CGuiMain::ActionDroppedItem(ZItem*)
{
    if (!m_flags.skipAmmo)
        UpdateWeaponDisplay(0);
}

void CGuiMain::ActionRightHandItem(ZItem* item)
{
    if (!m_flags.skipAmmo)
    {
        bool dual = false;
        if (item)
        {
            if (!stricmp(objectName(item), "GunHardballer") || !stricmp(objectName(item), "GunHardballerSilenced"))
            {
                dual = true;
                ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
                if (hitman->IsDerivedFrom(ZHITMAN2::TypeID))
                {
                    item = hitman->GetDualWeapon();
                    m_flags.skipRefill = false;
                }
            }
            if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
            {
                FillWeapon(item, dual);
                m_flags.skipRefill = false;
            }
        }
        if (!dual)
        {
            m_osd->AmmoSetItem(item);
            m_heldItem = g_pSysInterface->m_engine->GeomPtrToRef(item);
        }
    }
    m_flags.skipAmmo = false;
}

void CGuiMain::ActionInventoryItem(ZItem*)
{
    UpdateWeaponDisplay(0);
}

void CGuiMain::EquippingDualWeapon(ZItem* item)
{
    m_osd->AmmoSetItem(item);
    m_flags.skipRefill = false;
    m_flags.dualWeapon = true;
    static_cast<ZItemWeapon*>(item)->SetBulletInChamber(true);
}

void CGuiMain::UnEquippingDualWeapon(ZItem*)
{
    UpdateWeaponDisplay(0);
    m_flags.dualWeapon = false;
}

unsigned int CGuiMain::UpdateInventory()
{
    unsigned int count = 0;
    REFTAB32 items;
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 2260), &items);
    m_equipmentCount = 0;
    m_weaponCount = 0;
    m_geom->SendCommand(m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLEAR", 2264), 0);
    m_geom->SendCommand(m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLEAR", 2265), 0);
    if (items.Count())
    {
        RefRun run;
        REH2_FOR_EACH_REF(&items, run, ref)
        {
            ++count;
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (!item)
                continue;
            const char* name = objectName(item->GetItemTemplate());
            MYSTR label;
            SEntry entry;
            entry.ref = ref;
            entry.priority = 0;
            if (name && strlen(name))
            {
                label = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/ShortNames", name);
                strncpy(entry.text, label, sizeof(entry.text));
            }
            if (strcmp("GunHardballer", name) && strcmp("GunHardballerSilenced", name))
            {
                if (item->IsDerivedFrom(ZItemWeapon::TypeID))
                {
                    ++m_weaponCount;
                    m_geom->SendCommand(m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTADDENTRY", 2290), &entry);
                }
                else if (!item->IsDerivedFrom(ZItemAmmo::TypeID))
                {
                    ++m_equipmentCount;
                    if (!strcmp(name, "Binoculars"))
                        entry.priority = 1000;
                    if (!strcmp(name, "NightvisionGoggles"))
                        entry.priority = 999;
                    m_geom->SendCommand(m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTADDENTRY", 2300), &entry);
                }
            }
        }
    }
    return count;
}

void CGuiMain::OpenInventory()
{
    NotifyInventoryOpened(this, true, 2314);
    g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_enter);
    bool active = true;
    if (!m_weaponCount)
    {
        m_flags.equipmentActive = true;
        m_activeList = m_itemListRef;
        m_geom->SendCommand(m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 2327), &active);
        active = false;
        m_geom->SendCommand(m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 2329), &active);
    }
    else
    {
        m_flags.weaponsActive = true;
        m_activeList = m_weaponsList;
        m_geom->SendCommand(m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 2337), &active);
        active = false;
        m_geom->SendCommand(m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 2339), &active);
    }
    m_details.OpenItemView();
    m_backBlack->Hide(false);
    m_backgroundCamera->ActivateCam();
    g_pSysInterface->m_engine->PauseScene(true);
    SEntry* selected = 0;
    m_geom->SendCommand(m_activeList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTGETSELECTED", 2348), &selected);
    if (selected)
        m_details.RefreshItemView(REH2_RESOLVE_ITEM(selected->ref));
}

void CGuiMain::SwapActive()
{
    if (m_weaponCount > 0 && m_equipmentCount > 0)
    {
        g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_cursor);
        m_flags.equipmentActive = !m_flags.equipmentActive;
        m_flags.weaponsActive = !m_flags.weaponsActive;
        m_activeList = m_flags.equipmentActive ? m_itemListRef : m_weaponsList;
        m_geom->SendCommand(m_itemListRef, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", 2362), 0);
        m_geom->SendCommand(m_weaponsList, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", 2363), 0);
    }
}

void CGuiMain::DropItemInHand()
{
    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
    if (hitman && hitman->IsDerivedFrom(ZHITMAN2::TypeID) && !hitman->DualWeaponsDrop())
    {
        ZItem* item = hitman->GetRHandItem();
        REF right = g_pSysInterface->m_engine->GeomPtrToRef(item);
        if (right)
        {
            CCom com;
            com.SetVal("rItem", (int)right);
            m_geom->SendCommand(m_hitman, m_DROPITEM, &com);
        }
        else
        {
            REF left = g_pSysInterface->m_engine->GeomPtrToRef(hitman->GetLHandItem());
            if (left)
            {
                CCom com;
                com.SetVal("rItem", (int)left);
                m_geom->SendCommand(m_hitman, m_DROPITEM, &com);
            }
        }
    }
}

void CGuiMain::LoadSelectedInventory()
{
    CSaveInv save;
    unsigned short addItem = REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 2408);
    save.GetNrSelected();
    save.GetNrAmmo();
    int equip = 1000;
    ZGROUP* items = ItemsGroup();
    ZGROUP* weapons = WeaponsGroup();
    CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
    if (global && global->GetVal("lNextSceneNoWeaponSelection"))
    {
        global->RemoveVal("lNextSceneNoWeaponSelection", 0);
        m_flags.noWeaponSelection = true;
    }
    else
        m_flags.noWeaponSelection = false;
    if (weapons)
    {
        int count = save.GetNrSelected();
        for (int i = 0; i < count; ++i)
        {
            ZItemTemplate* type = static_cast<ZItemTemplate*>(weapons->FindGeom(save.GetSelectedWeapon(i), 0));
            if (type)
            {
                REF ref = g_pSysInterface->m_engine->GeomPtrToRef(type);
                if (ref && !HasItem(objectName(type), true))
                {
                    m_geom->SendCommand(m_hitman, addItem, (void*)ref);
                    if (type->GetItemSize() == ZItemTemplate::Large)
                    {
                        strcpy(m_weaponType, save.GetSelectedWeapon(i));
                        equip = i;
                    }
                    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(
                        m_inventory->GetItemFromItemTemplate(type, false)));
                    if (weapon)
                    {
                        int rounds = weapon->GetProjectilesPerMagazine();
                        weapon->SetProjectilesInMagazine(rounds);
                    }
                    save.GetSelectedWeapon(i);
                }
            }
            else
                save.GetSelectedWeapon(i);
        }
        int projectiles = 0;
        int ammoCount = save.GetNrAmmo();
        for (int j = 0; j < ammoCount; ++j)
        {
            ZItemTemplate* type = static_cast<ZItemTemplate*>(weapons->FindGeom(save.GetAmmo(j, projectiles), 0));
            if (type)
            {
                REF ammoRef = g_pSysInterface->m_engine->GeomPtrToRef(type);
                m_geom->SendCommand(m_hitman, addItem, (void*)ammoRef);
                ZItemAmmo* ammo = static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(
                    m_inventory->GetItemFromItemTemplate(type, false)));
                ammo->SetNrProjectiles(projectiles);
            }
        }
        ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(m_hitman));
        if (equip < 1000 && !hitman->IsInCutsequence())
            UseItemIfAvailable(save.GetSelectedWeapon(equip), true);
    }
}

void CGuiMain::LoadAllInventory(REFTAB32* weapons, REFTAB32* ammo)
{
    CSaveInv save;
    RefRun weaponRun;
    HideMissionObjects(weapons, weaponRun);
    RefRun ammoRun;
    HideMissionObjects(ammo, ammoRun);
    int count = save.GetNrChooseable();
    for (int i = 0; i < count; ++i)
    {
        ZItem* weapon = FindWeapon(weapons, ammo, save.GetChooseable(i));
        if (weapon)
            weapon->MakeActive();
    }
}

ZItem* CGuiMain::FindWeapon(REFTAB32* weapons, REFTAB32* ammo, char* name)
{
    if (weapons)
    {
        RefRun run;
        REH2_FOR_EACH_REF(weapons, run, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            ZItemTemplateWeapon* type = static_cast<ZItemTemplateWeapon*>(item->GetItemTemplate());
            if (stristr(objectName(type), name))
            {
                if (type->CanHaveMagazines())
                {
                    const char* ammoName = objectName(type->GetAmmoTemplate(0));
                    if (ammo)
                    {
                        RefRun scan;
                        REH2_FOR_EACH_REF(ammo, scan, id)
                        {
                            ZItem* box = REH2_RESOLVE_ITEM(id);
                            if (!strcmp(objectName(box->GetItemTemplate()), ammoName))
                                box->MakeActive();
                        }
                    }
                }
                return item;
            }
        }
    }
    return 0;
}

void CGuiMain::SaveCurrentInventory(bool init)
{
    CSaveInv save;
    if (!m_flags.noWeaponSelection && !init)
        save.ClearAmmo();
    if (init)
        return;
    save.ClearSelected();
    REFTAB32 items;
    RefRun ammoRun;
    RefRun weaponRun;
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 2587), &items);
    {
        REH2_FOR_EACH_REF(&items, ammoRun, ref)
        {
            ZItem* item = static_cast<ZItem*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            ZItemTemplate* type = item->GetItemTemplate();
            if (type->IsDerivedFrom(ZItemTemplateAmmo::TypeID))
            {
                MYSTR name = objectName(type);
                ZItemAmmo* ammo = static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                int projectiles = ammo->GetNrProjectiles();
                save.AddAmmo(name, projectiles, true);
            }
        }
    }
    {
        REH2_FOR_EACH_REF(&items, weaponRun, ref)
        {
            ZItemWeapon* weapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            ZItemTemplate* type = weapon->GetItemTemplate();
            if (type->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
            {
                MYSTR name = objectName(type);
                if (strcmp(name, "CloseCombatFiberWire"))
                {
                    save.AddChooseableWeapon(objectName(type));
                    int count = weapon->GetProjectilesInMagazine();
                    if (count)
                    {
                        ZItemTemplateAmmo* ammo = weapon->GetAmmoTemplate();
                        if (ammo)
                            save.AddAmmo(objectName(ammo), count, false);
                    }
                    if (m_flags.noWeaponSelection)
                        save.SelectWeapon(objectName(type), true);
                }
            }
        }
    }
}

void CGuiMain::WriteSubTitle(const char* text)
{
    if (m_subtitle && g_pSysInterface->GetConfiguration()->GetGenericInt("Subtitles", 1))
    {
        if (text)
        {
            m_flags.subtitle = true;
            m_subtitle->Hide(false);
            m_outline->Hide(false);
            if (*text)
            {
                WriteSubtitlePair(m_subtitle, m_outline, text);
            }
            else
            {
                ClearSubtitlePair(m_subtitle, m_outline);
                m_osd->DisableInfos(false);
            }
            GetSystem()->GetCamera()->ActivateCam();
            if (!strcmp(text, ""))
            {
                m_osd->DisableInfos(false);
                if (m_flags.subtitle)
                    m_camera->DeactivateCam();
                m_flags.subtitle = false;
            }
            else
            {
                // Windows sets and then tests this flag even on the nonempty path.
                m_flags.subtitle = true;
                if (!m_flags.subtitle)
                    m_camera->ActivateCam();
                m_osd->DisableInfos(true);
            }
        }
        else
        {
            if (m_flags.subtitle)
                m_camera->DeactivateCam();
            m_flags.subtitle = false;
            ClearSubtitlePair(m_subtitle, m_outline);
            m_osd->DisableInfos(false);
        }
    }
    else
        m_osd->DisableInfos(false);
}

void CGuiMain::ShowWeaponsDisplay(bool show)
{
    unsigned int refs[] = { m_itemListRef, m_weaponsList, 0 };
    m_osd->ShowAmmo(show);
    m_osd->ShowStress(show);
    for (int i = 0; refs[i]; ++i)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(refs[i]);
        if (geom)
        {
            if (!show)
                geom->Hide(true);
            else
            {
                bool hide = false;
                switch (i)
                {
                case 0: hide = !m_flags.equipmentActive; break;
                case 1: hide = !m_flags.weaponsActive; break;
                }
                geom->Hide(hide);
            }
        }
    }
}

void CGuiMain::AllignDisplays()
{
    float width = g_pSysInterface->m_displayWidth;
    ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(m_itemListRef);
    float pos[3] = {24, 20, 0};
    first->SetPos(pos);
    ZGEOM* second = g_pSysInterface->m_engine->GeomRefToPtr(m_weaponsList);
    pos[0] = width + 616.0f - 640.0f;
    pos[1] = 20;
    pos[2] = 0;
    second->SetPos(pos);
    float widthScale = (g_pSysInterface->m_displayWidth + 1) / 4;
    float heightScale = (g_pSysInterface->m_displayHeight + 1) / 4;
    float scale[2] = { widthScale, heightScale };
    m_backBlack->SetScale(scale, false);
    if (m_subtitle)
    {
        m_outline = FindSubtitleOutline(m_subtitle);
        m_subtitle->SetPos(10, g_pSysInterface->m_displayHeight - 10, 0);
        m_outline->SetPos(8, g_pSysInterface->m_displayHeight - 8, 0);
        float textWidth = g_pSysInterface->m_displayWidth - 20;
        float factor = GetSystem()->m_widthScale;
        textWidth /= factor;
        SetSubtitleWidth(m_subtitle, m_outline, textWidth);
    }
}

void CGuiMain::HideOSD(bool hide)
{
    unsigned int level = ReadSceneCom("LevelControl");
    if (!level)
        hide = true;
    m_osd->Show(!hide);
}

void CGuiMain::SniperScope(bool enabled)
{
    m_actionList->Count();
    m_osd->AmmoHideName(enabled);
    m_osd->SniperScope(enabled, false);
}

void CGuiMain::NightvisionMode(bool enabled)
{
    m_osd->SniperScope(enabled, true);
    m_osd->ShowHealth(true);
    m_osd->ShowStress(true);
}

bool CGuiMain::CanPickupAmmo(ZItemTemplateAmmo* type)
{
    REF ref = HasItem(objectName(type), false);
    if (ref)
    {
        ZItemAmmo* ammo = static_cast<ZItemAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        if (ammo)
        {
            int limit;
            switch (static_cast<ZItemTemplateAmmo*>(ammo->GetItemTemplate())->GetAmmoType())
            {
            case ZItemTemplateAmmo::AmmoDart: limit = 30; break;
            case ZItemTemplateAmmo::AmmoPistol: limit = 90; break;
            case ZItemTemplateAmmo::AmmoSMG: limit = 120; break;
            case ZItemTemplateAmmo::Ammo556: limit = 90; break;
            case ZItemTemplateAmmo::Ammo762: limit = 90; break;
            case ZItemTemplateAmmo::AmmoMG: limit = 120; break;
            case ZItemTemplateAmmo::AmmoMagnum: limit = 90; break;
            case ZItemTemplateAmmo::AmmoSniper: limit = 24; break;
            case ZItemTemplateAmmo::AmmoShotgun: limit = 20; break;
            case ZItemTemplateAmmo::Ammo50: limit = 18; break;
            case ZItemTemplateAmmo::Ammo22: limit = 90; break;
            default: limit = 50; break;
            }
            if (ammo->GetNrProjectiles() >= limit)
            {
                m_osd->DisplayInfo("AllLevels/Info/FullAmmo");
                return false;
            }
        }
    }
    return true;
}

void CGuiMain::OpenMapMenu()
{
    GetSystem()->PushWindow(m_mapMenuRef);
    m_flags.mapMenu = true;
}

// SLUS 0x1efd20 is empty. The Windows call targets a shared return.
void CGuiMain::CloseMapMenu()
{
}

bool CGuiMain::Save(ZSaveGame* save)
{
    if (!CWinEvent<ZWINGROUP>::Save(save))
        return false;
    *save << m_hitman;
    *save << m_owners;
    *save << m_enter;
    *save << m_exit;
    *save << m_cursor;
    *save << m_osdOwner;
    *save << m_subtitleRef;
    *save << m_titleFont;
    *save << m_textFont;
    *save << m_buttonsRef;
    *save << m_actionsRef;
    *save << m_quickInventoryRef;
    *save << m_heldItem;
    *save << m_activeList;
    *save << m_itemListRef;
    *save << m_equipmentCount;
    *save << m_weaponsList;
    *save << m_weaponCount;
    *save << m_backBlackRef;
    *save << m_backgroundCameraRef;
    *save << m_backgroundGroupRef;
    *save << m_mapMenuRef;
    *save << m_ref;
    *save << m_disableCount;
    save->Add(&m_flags, sizeof(m_flags));
    *save << m_restoreOsdAt;
    *save << m_weaponType;
    *save << m_outline;
    for (int i = 0; i < 4; ++i)
        *save << m_lastWeapon[i];
    m_details.Save(save);
    return true;
}

bool CGuiMain::Load(ZLoadGame* load)
{
    if (!CWinEvent<ZWINGROUP>::Load(load))
        return false;
    *load >> m_hitman;
    *load >> m_owners;
    *load >> m_enter;
    *load >> m_exit;
    *load >> m_cursor;
    *load >> m_osdOwner;
    *load >> m_subtitleRef;
    m_subtitle = static_cast<ZLINEOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_subtitleRef));
    *load >> m_titleFont;
    *load >> m_textFont;
    *load >> m_buttonsRef;
    *load >> m_actionsRef;
    m_actions.count = 0;
    *load >> m_quickInventoryRef;
    *load >> m_heldItem;
    *load >> m_activeList;
    *load >> m_itemListRef;
    *load >> m_equipmentCount;
    *load >> m_weaponsList;
    *load >> m_weaponCount;
    *load >> m_backBlackRef;
    *load >> m_backgroundCameraRef;
    *load >> m_backgroundGroupRef;
    m_backgroundCamera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_backgroundCameraRef));
    *load >> m_mapMenuRef;
    *load >> m_ref;
    *load >> m_disableCount;
    load->Get(&m_flags, sizeof(m_flags));
    *load >> m_restoreOsdAt;
    *load >> m_weaponType;
    *load >> (ZGEOM*&)m_outline;
    for (int i = 0; i < 4; ++i)
        *load >> m_lastWeapon[i];
    m_details.Load(load);
    return true;
}

void CGuiMain::Load2()
{
    LoadInit();
    MakeASActionsExclusive(m_flags.asExclusive);
    MakeISActionsExclusive(m_flags.isExclusive);
    m_details.Load2();
}

void CGuiMain::Load3()
{
    AllignDisplays();
}

void CGuiMain::LoadInit()
{
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapGeneralActionsInstance, "GeneralActions", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapActionSelectionClosedInstance, "ActionSelectionClosed", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapInventorySelectionOpenInstance, "InventorySelectionOpen", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapInventorySelectionClosedInstance, "InventorySelectionClosed", 0);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapQuickInvClosedInstance, "QuickInvClosed", 0);
    SetSceneGeomRef("CUI", m_geom);
    SetSceneGeomRef("rOSD", m_geom);
    m_actDropItem = g_pSysInterface->m_actions->GetActionID("DropItem");
    m_actCloseCombat = g_pSysInterface->m_actions->GetActionID("CloseCombat");
    m_actPistols = g_pSysInterface->m_actions->GetActionID("Pistols");
    m_actSMG = g_pSysInterface->m_actions->GetActionID("SMG");
    m_actRifles = g_pSysInterface->m_actions->GetActionID("Rifles");
    m_actBinoculars = g_pSysInterface->m_actions->GetActionID("Binoculars");
    m_actNightvision = g_pSysInterface->m_actions->GetActionID("Nightvision");
    m_actLockpick = g_pSysInterface->m_actions->GetActionID("Lockpick");
    m_actKeyArrowUp = g_pSysInterface->m_actions->GetActionID("KeyArrowUp");
    m_actKeyArrowDown = g_pSysInterface->m_actions->GetActionID("KeyArrowDown");
    m_actSelectForward = g_pSysInterface->m_actions->GetActionID("SelectForward");
    m_actSelectBackward = g_pSysInterface->m_actions->GetActionID("SelectBackward");
    m_actSelectRight = g_pSysInterface->m_actions->GetActionID("SelectRight");
    m_actSelectLeft = g_pSysInterface->m_actions->GetActionID("SelectLeft");
    m_actSelectNext = g_pSysInterface->m_actions->GetActionID("SelectNext");
    m_actSelectPrev = g_pSysInterface->m_actions->GetActionID("SelectPrev");
    m_actOSDCancel = g_pSysInterface->m_actions->GetActionID("OSDCancel");
    m_actMapMenu = g_pSysInterface->m_actions->GetActionID("MapMenu");
    m_actMapMenuSelect = g_pSysInterface->m_actions->GetActionID("MapMenuSelect");
    m_actQI_OpenQuickInv = g_pSysInterface->m_actions->GetActionID("QI_OpenQuickInv");
    m_actAS_OpenSelection = g_pSysInterface->m_actions->GetActionID("AS_OpenSelection");
    m_actIS_OpenSelection = g_pSysInterface->m_actions->GetActionID("IS_OpenSelection");
    m_actIS_CloseSelection = g_pSysInterface->m_actions->GetActionID("IS_CloseSelection");
    m_actIS_CloseSelection2 = g_pSysInterface->m_actions->GetActionID("IS_CloseSelection2");
    m_actIS_DropItem = g_pSysInterface->m_actions->GetActionID("IS_DropItem");
    m_actIS_Equip = g_pSysInterface->m_actions->GetActionID("IS_Equip");
    m_actIS_Toggle = g_pSysInterface->m_actions->GetActionID("IS_Toggle");

    m_inventory = 0;
    ZGEOM* player = g_pSysInterface->m_engine->GeomRefToPtr(m_hitman);
    if (player)
    {
        CInventory* inventory = static_cast<CInventory*>(player->FindEvent("Inventory"));
        if (inventory)
            m_inventory = inventory;
    }
    unsigned int osd = ReadSceneCom("ObjectDrawOSD");
    m_osd = static_cast<ZOnScreenDisplay*>(g_pSysInterface->m_engine->GeomRefToPtr(osd));
    m_camera = GetSystem()->GetCamera();
    m_player = player;
    m_actionList = 0;
    BindDisplayEvent(m_actionList, m_actionsRef, "SelectListDraw");
    BindDisplayEvent(m_quickInventory, m_quickInventoryRef, "SelectListDraw");
    ClearSubtitlePair(m_subtitle, m_outline);
    m_backBlack = static_cast<ZWINPIC*>(g_pSysInterface->m_engine->GeomRefToPtr(m_backBlackRef));
    m_backgroundCamera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_backgroundCameraRef));
    m_backgroundCamera->SetCameraRoot(m_backgroundGroupRef);
    ExcludeCameraRootFromParent(m_backgroundGroupRef);
    m_backgroundCamera->m_flags = ZCAMERA::SkipClear | ZCAMERA::IgnoreGates |
        ZCAMERA::DisableFog | ZCAMERA::SkipPlaneCulling;
    m_backgroundCamera->SetBackColor(0xff000000);
    m_backgroundCamera->m_clearMode = ZCAMERA::ClearScene;
    g_pSysInterface->m_currentRender->AddCamera(m_backgroundCamera, 1200.0f);
    m_backgroundCamera->DeactivateCam();

    float width = (g_pSysInterface->m_displayWidth + 1) / 4;
    if (g_pSysInterface->m_currentRender->IsWideScreen())
    {
        float pos[3] = {((width * (4.0f / 3.0f)) * 2) * -0.25f, 0, 200};
        m_backBlack->SetPos(pos);
    }
}

#pragma pack(push, 1)
class CMapMenu : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load3();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);

    bool m_cameraActive;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_MapMenu_ClassInfo(
    "ZWINDOW_MapMenu", sizeof(CMapMenu), 0, "MapMenu", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMapMenu>::AllocOne);

static inline void CenterMapMenu(ZWINDOW* const& window)
{
    float center[3], size[3];
    window->CalcRealCenSize(center, size);
    size[0] = float_ceil((g_pSysInterface->m_displayWidth >> 1) - size[0]);
    size[1] = float_ceil((g_pSysInterface->m_displayHeight >> 1) - size[1]);
    window->SetPos(size);
}

inline void CMapMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    CenterMapMenu(m_geom);
    m_geom->Hide(true);
}

inline void CMapMenu::Load3()
{
    CMenuWindow::Load3();
    CenterMapMenu(m_geom);
}

inline bool CMapMenu::OnCommand(unsigned int command)
{
    unsigned int level = ReadSceneCom("LevelControl");
    switch (command)
    {
    case 1:
        GetSystem()->PopWindow();
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("ToggleMap", 3296), 0);
        break;
    case 2:
        GetSystem()->PopWindow();
        m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("ToggleBriefing", 3300), 0);
        break;
    case 3:
        GetSystem()->PopWindow();
        break;
    }
    return false;
}

inline bool CMapMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    (char*)m_geom->CalcTotalName(true);
    unsigned int osd = ReadSceneCom("rOSD");
    if (opening)
    {
        g_pSysInterface->m_engine->PauseScene(true);
        GetSystem()->SetShowMouse(true);
        ZCAMERA* camera = GetSystem()->GetCamera();
        m_cameraActive = (camera->m_flags & ZCAMERA::Active) != 0;
        camera->ActivateCam();
    }
    ShowMenuBlack(m_geom, osd, true, 3323);
    unsigned int briefing = ReadSceneCom("rBRIEFINGMENU");
    if (briefing)
    {
        bool available;
        m_geom->SendCommand(briefing, REH2_REGISTER_MESSAGE("BriefingAvailable", 3329), &available);
        ZCONTROL* control = FindControl(2);
        if (available)
            control->Enable();
        else
            control->Disable();
    }
    NotifyMapMenuOpened(m_geom, osd, true, 3339);
    g_pSysInterface->m_actions->DeActivateMap("LevelControl");
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("Svedig", false);
    return CMenuWindow::OnWindowOpen(sender, opening);
}

inline bool CMapMenu::OnWindowClose(unsigned int sender, bool closing)
{
    unsigned int osd = ReadSceneCom("rOSD");
    if (closing)
    {
        GetSystem()->SetShowMouse(false);
        g_pSysInterface->m_engine->PauseScene(false);
        ShowMenuBlack(m_geom, osd, false, 3356);
        ZCAMERA* camera = GetSystem()->GetCamera();
        if (!m_cameraActive)
            camera->DeactivateCam();
    }
    NotifyMapMenuOpened(m_geom, osd, false, 3364);
    g_pSysInterface->m_actions->ActivateMap("LevelControl");
    g_pSysInterface->m_actions->MakeActionExclusiveOwnerOfNodes("Svedig", false);
    return CMenuWindow::OnWindowClose(sender, closing);
}
