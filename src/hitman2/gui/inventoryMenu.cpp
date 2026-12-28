#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\inventoryMenu.cpp"

#include "hitman2/gui/MainMenu.h"
#include "hitman2/gui/menu_scene_inline.h"
#include "hitman2/characters/globalval.h"
#include "hitman2/gui/invdetails.h"
#include "hitman2/gui/saveinv.h"
#include "engine/enginedata/resourcecollection.h"
#include "hitman2/gui/selectionentry.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zcontrol.h"
#include "engine/audio/soundset_inline.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zmath.h"
#include "engine/drawing/renderbase.h"
#include "engine/geomsextend/zitem.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/ccom.h"
#include <string.h>
#include "engine/geomsextend/itemgroups_inline.h"
#include "hitman2/gui/invdetails_inline.h"
#include "hitman2/characters/inventoryammo_inline.h"

// Field names are provisional. The offsets reflect the packed Windows objects.
#pragma pack(push, 1)
class CInventoryMenuControls : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Init2();
    virtual bool OnClick(float x, float y);
    virtual bool OnCommand(unsigned int command);
    virtual bool OnFocusChanged(unsigned int previous, unsigned int current);
    virtual void FrameUpdate();

    // Packed ZCONTROL IDs. Both lists have five rows followed by two arrows.
    enum {
        Missions = 1, Continue = 2, Back = 3,
        AvailableFirst = 5, AvailableDown = 10, AvailableUp = 11,
        EquippedFirst = 12, EquippedLast = 16, EquippedDown = 17, EquippedUp = 18
    };

    void HidePreviousButton(unsigned int previous)
    {
        ZCONTROL* old = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(previous));
        ShowSelectButton(old, false);
    }

    unsigned int m_menu;
    bool m_unknown_00a0;
    bool m_clicked;
    bool m_weaponControl;
    float m_left;
    float m_right;
    float m_top;
    float m_bottom;
};

class CInventoryMenu : public CWinEvent<ZWINGROUP>
{
public:
    virtual void Init(ZWINGROUP* group, DBREAD& input);
    virtual void Init2();
    virtual void End();
    virtual int Command(unsigned short message, void* data);
    virtual void FrameUpdate();

    // Shared expression in Command, FrameUpdate and SwapActive.
    void FocusControl(const unsigned int& ref)
    {
        ZWINGROUP* focus = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        GetSystem()->SetFocusedControl(focus);
    }

    void HighlightLists(bool available, bool equipped, int firstLine)
    {
        bool highlight = available;
        m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", firstLine), &highlight);
        highlight = equipped;
        m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", firstLine + 2), &highlight);
    }

    void ClearHighlights(int firstLine)
    {
        bool highlight = false;
        m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", firstLine), &highlight);
        m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", firstLine + 1), &highlight);
        m_listFocus = false;
    }

    void SwapActive();
    void EquipItem();
    void UnEquipItem();
    void HighlightAvailable();
    void HighlightEquipped();
    void CloseSelection();
    unsigned int HasItem(SEntry* entry);
    bool IsLarge(SEntry* entry);
    bool IsSMG(SEntry* entry);
    void UpdateAvailableList();
    void RefreshItemView();
    ZItem* FindWeapon(const char* name);

    unsigned short m_msgEnableAvailable;
    unsigned short m_msgEnableEquipped;
    unsigned short m_msgDisableFocus;
    unsigned short m_msgContinue;
    unsigned short m_msgSetAbsAvailable;
    unsigned short m_msgSetAbsEquipped;
    unsigned short m_msgUp;
    unsigned short m_msgDown;
    unsigned short m_msgEquip;
    unsigned short m_msgDrop;
    unsigned short m_msgWpnControlOn;
    unsigned short m_msgWpnControlOff;
    unsigned int m_hitman;
    REFTAB32 m_unknown_008e;
    REF m_available;
    REF m_equipped;
    REF m_titleFont;
    REF m_textFont;
    REF m_backgroundRef;
    unsigned int m_missionsButton;
    unsigned int m_refA;
    unsigned int m_continueButton;
    unsigned int m_refB;
    unsigned int m_backButton;
    unsigned int m_refC;
    // Init2 builds a terminated list of seven controls, starting
    // with the one that receives focus for the equipped list.
    unsigned int m_equippedControls[7];
    unsigned int m_availableFocus;
    REF m_backgroundCameraRef;
    int m_equip;
    int m_unEquip;
    int m_enter;
    int m_exit;
    SREF m_sound;
    unsigned int m_active;
    int m_availableCount;
    int m_equippedCount;
    bool m_availableActive;
    bool m_equippedActive;
    bool m_highlightAvailable;
    bool m_highlightEquipped;
    bool m_firstFrame;
    bool m_listFocus;
    bool m_hasLarge;
    bool m_hasSMG;
    bool m_weaponControl;
    // Separate from the game-controller option. SLUS enables this
    // in Init2 for explicit list focus and the Triangle action.
    bool m_consoleNavigation;
    REFTAB32 m_selected;
    CInvDetails m_details;
    REFTAB32 m_inventory;
};
#pragma pack(pop)

// SLUS global. Windows type and placement are inferred from storage order.
int Link_InventoryMenu = 0;

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_InventoryMenuControls_ClassInfo(
    "ZWINDOW_InventoryMenuControls", sizeof(CInventoryMenuControls), 0, "InventoryMenuControls", "ZWINDOW",
    2, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CInventoryMenuControls>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_InventoryMenu_ClassInfo(
    "ZWINGROUP_InventoryMenu", sizeof(CInventoryMenu), 0, "InventoryMenu", "ZWINGROUP",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CInventoryMenu>::AllocOne);

SInputActionDefinition ZActionMapActionsInventoryMenu[] = {
    {"IS_CloseSelection", ActionActivation::Tap, "M_RBUTTON", "0", 0, 0, 0},
    {"SelectNext", ActionActivation::Tap, "M_WHEEL_DOWN", "0", 0, 0, 0},
    {"SelectPrev", ActionActivation::Tap, "M_WHEEL_UP", "0", 0, 0, 0},
    {"SelectForward", ActionActivation::Tap, "K_W", "0", 0, 0, 0},
    {"SelectBackward", ActionActivation::Tap, "K_S", "0", 0, 0, 0},
    {"IS_KeyArrowUp", ActionActivation::Tap, "K_UP", "0", 0, 0, 0},
    {"IS_KeyArrowDown", ActionActivation::Tap, "K_DOWN", "0", 0, 0, 0},
    {"IS_DropItem", ActionActivation::Tap, "K_G", "0", 0, 0, 0},
    {"IS_Equip", ActionActivation::Tap, "M_LBUTTON", "0", 0, 0, 0},
    {"IS_EquipHold", ActionActivation::Hold, "M_LBUTTON", "0", 0, 0, 0},
    {"IS_EquipEnter", ActionActivation::Tap, "K_RETURN", "0", 0, 0, 0},
    {"IS_Toggle", ActionActivation::Tap, "M_MBUTTON", "0", 0, 0, 0},
    {"IS_Right", ActionActivation::Tap, "K_RIGHT", "0", 0, 0, 0},
    {"IS_Left", ActionActivation::Tap, "K_LEFT", "0", 0, 0, 0},
    {"Triangle", ActionActivation::Tap, "K_T", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(InventoryMenu, false)

void CInventoryMenuControls::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_menu = (unsigned int)input;
    m_unknown_00a0 = false;
    m_weaponControl = false;
}

void CInventoryMenuControls::Init2()
{
    GetSystem()->AddSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom, 10.0f, false);
    GetSystem()->AddSubscriber(ZWM_MOUSE_MOVE, _evdata(0u), m_geom, 20.0f, false);
    GetSystem()->AddSubscriber(ZWM_CLICK, _evdata(0u), m_geom, 30.0f, false);
    GetSystem()->AddSubscriber(ZWM_KEY_DOWN, _evdata(0u), m_geom, 10.0f, false);
    m_left = 40;
    m_right = 600.0 + (g_pSysInterface->m_displayWidth - 640);
    m_top = 140;
    m_bottom = 400.0 + (g_pSysInterface->m_displayHeight - 480);
}

bool CInventoryMenuControls::OnClick(float, float)
{
    m_clicked = true;
    return false;
}

static inline void ReturnFromInventory(MYSTR& previous)
{
    previous = PopGlobalVal("strPrevScene");
    if (strcmp(previous, ""))
    {
        g_pSysInterface->m_engine->GetGlobalCom()->RemoveVal("strCurrentBriefing", 0);
        g_pSysInterface->m_engine->PushScene(previous);
    }
}

bool CInventoryMenuControls::OnCommand(unsigned int command)
{
    if (command == Missions)
    {
        PopMenuScenes();
        GetSystem()->RemoveSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_MOUSE_MOVE, _evdata(0u), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN, _evdata(0u), m_geom);
        PushGlobalVal("strPrevScene", g_pSysInterface->m_engine->GetSceneName());
        g_pSysInterface->m_engine->PushScene("AllLevels/LevelMenu");
    }
    else if (command == Continue)
    {
        GetSystem()->RemoveSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_MOUSE_MOVE, _evdata(0u), m_geom);
        GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN, _evdata(0u), m_geom);
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_CONTINUE", 84), 0);
    }
    else if (command == Back)
    {
        g_pSysInterface->m_engine->PopScene();
        MYSTR previous;
        ReturnFromInventory(previous);
    }
    else if (command == AvailableDown || command == EquippedDown)
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_DOWN", 98), 0);
    else if (command == AvailableUp || command == EquippedUp)
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_UP", 102), 0);
    else if (m_clicked && command >= AvailableFirst && command <= AvailableDown)
    {
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_EQUIP", 106), 0);
        m_clicked = false;
    }
    else if (m_clicked && command >= EquippedFirst && command <= EquippedLast)
    {
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_DROP", 111), 0);
        m_clicked = false;
    }
    return false;
}

bool CInventoryMenuControls::OnFocusChanged(unsigned int previous, unsigned int current)
{
    ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(current));
    if (!control)
        return false;
    if (!control->IsDerivedFrom(ZCONTROL::TypeID))
        return false;
    int id = control->GetControlId();
    if (id == Missions || id == Continue || id == Back)
    {
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_DISABLEFOCUS", 128), 0);
        CMenuWindow::OnFocusChanged(previous, current);
    }
    else if (id >= AvailableFirst && id <= AvailableUp)
    {
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_ENABLEAVAILABLE", 134), 0);
        HidePreviousButton(previous);
    }
    else if (id >= EquippedFirst && id <= EquippedUp)
    {
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_ENABLEEQUIPPED", 141), 0);
        HidePreviousButton(previous);
    }
    // Unlike OnCommand, focusing the down arrow also sends absolute row 5.
    if (id >= AvailableFirst && id <= AvailableDown)
    {
        int line = id - AvailableFirst;
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_SETABSAVAILABLE", 149), &line);
        HidePreviousButton(previous);
    }
    else if (id >= EquippedFirst && id <= EquippedLast)
    {
        int line = id - EquippedFirst;
        m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_SETABSEQUIPPED", 157), &line);
        HidePreviousButton(previous);
    }
    return false;
}

void CInventoryMenuControls::FrameUpdate()
{
    if (!g_pSysInterface->m_useGameController)
    {
        float mouse[2];
        GetSystem()->GetMousePos(mouse);
        if (m_weaponControl || (mouse[0] > m_left && mouse[0] < m_right &&
            mouse[1] < m_bottom && mouse[1] > m_top))
        {
            if (!m_weaponControl)
                m_geom->SendCommand(m_menu, REH2_REGISTER_MESSAGE("MSG_WPNCONTROLON", 175), 0);
            m_weaponControl = true;
        }
        else
            m_weaponControl = false;
    }
    CMenuWindow::FrameUpdate();
}

void CInventoryMenu::Init(ZWINGROUP*, DBREAD& input)
{
    m_hitman = 0;
    m_available = (unsigned int)input;
    m_equipped = (unsigned int)input;
    m_titleFont = (unsigned int)input;
    m_textFont = (unsigned int)input;
    input.GetRefTab(&m_inventory);
    m_backgroundRef = (unsigned int)input;
    m_missionsButton = (unsigned int)input;
    m_continueButton = (unsigned int)input;
    m_backButton = (unsigned int)input;
    m_equippedControls[0] = (unsigned int)input;
    m_equippedControls[1] = (unsigned int)input;
    m_equippedControls[2] = (unsigned int)input;
    m_equippedControls[3] = (unsigned int)input;
    m_equippedControls[4] = (unsigned int)input;
    m_equippedControls[5] = (unsigned int)input;
    m_equippedControls[6] = (unsigned int)input;
    m_availableFocus = (unsigned int)input;
    int soundSet = (unsigned int)input;
    m_backgroundCameraRef = (unsigned int)input;
    if (g_pSysInterface->m_sound && soundSet)
    {
        m_equip = FindSoundSetMember(soundSet, "OSD_Equip*");
        m_unEquip = FindSoundSetMember(soundSet, "OSD_UnEquip*");
        m_enter = FindSoundSetMember(soundSet, "OSD_Enter*");
        m_exit = FindSoundSetMember(soundSet, "OSD_Exit*");
    }
    m_active = m_available;
    m_availableActive = true;
    m_equippedActive = false;
    m_highlightAvailable = true;
    m_highlightEquipped = false;
    m_firstFrame = true;
    m_listFocus = false;
    m_hasLarge = false;
    m_hasSMG = false;
    m_weaponControl = false;
    m_consoleNavigation = false;
    m_sound = 0;
    m_availableCount = 0;
    m_equippedCount = 0;
    m_msgEnableAvailable = REH2_REGISTER_MESSAGE("MSG_ENABLEAVAILABLE", 243);
    m_msgEnableEquipped = REH2_REGISTER_MESSAGE("MSG_ENABLEEQUIPPED", 244);
    m_msgDisableFocus = REH2_REGISTER_MESSAGE("MSG_DISABLEFOCUS", 245);
    m_msgContinue = REH2_REGISTER_MESSAGE("MSG_CONTINUE", 246);
    m_msgSetAbsAvailable = REH2_REGISTER_MESSAGE("MSG_SETABSAVAILABLE", 247);
    m_msgSetAbsEquipped = REH2_REGISTER_MESSAGE("MSG_SETABSEQUIPPED", 248);
    m_msgUp = REH2_REGISTER_MESSAGE("MSG_UP", 249);
    m_msgDown = REH2_REGISTER_MESSAGE("MSG_DOWN", 250);
    m_msgEquip = REH2_REGISTER_MESSAGE("MSG_EQUIP", 251);
    m_msgDrop = REH2_REGISTER_MESSAGE("MSG_DROP", 252);
    m_msgWpnControlOn = REH2_REGISTER_MESSAGE("MSG_WPNCONTROLON", 253);
    m_msgWpnControlOff = REH2_REGISTER_MESSAGE("MSG_WPNCONTROLOFF", 254);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapInventoryMenuInstance, "InventoryMenu", 0);
}

void CInventoryMenu::Init2()
{
    m_hitman = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround");
    ZGEOM* equipped = g_pSysInterface->m_engine->GeomRefToPtr(m_equipped);
    float pos[3];
    pos[2] = 0;
    if (equipped)
    {
        equipped->m_pBaseGeom->GetPos(pos);
        pos[0] += g_pSysInterface->m_displayWidth - 640;
        equipped->SetPos(pos);
    }

    float margin = 0;
    float scale = GetSystem()->m_widthScale;
    if (m_consoleNavigation)
        margin = scale * 20.0f;
    float extra = g_pSysInterface->m_displayWidth - 640;
    if (extra < 30)
        extra = 30;

    ZGEOM* control = g_pSysInterface->m_engine->GeomRefToPtr(m_missionsButton);
    control->m_pBaseGeom->GetPos(pos);
    pos[0] = float_floor(scale * pos[0] + extra + margin);
    pos[1] += g_pSysInterface->m_displayHeight - 480;
    control->SetPos(pos);
    control = g_pSysInterface->m_engine->GeomRefToPtr(m_continueButton);
    control->m_pBaseGeom->GetPos(pos);
    pos[0] = float_floor(scale * pos[0] + extra);
    pos[1] += g_pSysInterface->m_displayHeight - 480;
    control->SetPos(pos);
    control = g_pSysInterface->m_engine->GeomRefToPtr(m_backButton);
    control->m_pBaseGeom->GetPos(pos);
    pos[0] = float_floor(scale * pos[0] + margin * 0.5f + extra);
    pos[1] += g_pSysInterface->m_displayHeight - 480;
    control->SetPos(pos);

    unsigned int refs[] = {
        m_equippedControls[0], m_equippedControls[1], m_equippedControls[2],
        m_equippedControls[3], m_equippedControls[4], m_equippedControls[5],
        m_equippedControls[6], 0
    };
    for (int i = 0; refs[i]; ++i)
    {
        control = g_pSysInterface->m_engine->GeomRefToPtr(refs[i]);
        control->m_pBaseGeom->GetPos(pos);
        pos[0] += g_pSysInterface->m_displayWidth - 640;
        control->SetPos(pos);
    }

    InitInventoryDetails(m_details, this, m_titleFont, m_textFont, true);
    GetSystem()->SetClearScreen(true);
    if (!g_pSysInterface->m_useGameController)
        GetSystem()->SetShowMouse(true);
    else
    {
        m_listFocus = true;
        GetSystem()->SetShowMouse(false);
    }
    float size[2] = {g_pSysInterface->m_displayWidth / 640.0f,
        g_pSysInterface->m_displayHeight / 480.0f};
    ZWINPIC* background = static_cast<ZWINPIC*>(g_pSysInterface->m_engine->GeomRefToPtr(m_backgroundRef));
    if (background)
    {
        ZGROUP* parent = static_cast<ZGROUP*>(background->Parent());
        background->SetScale(size, false);
        ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(m_backgroundCameraRef));
        if (camera)
        {
            parent->m_groupControl |= ZGROUP::SkipParentTraversal;
            camera->m_flags &= ~ZCAMERA::SkipClear;
            camera->m_flags |= ZCAMERA::IgnoreGates;
            camera->m_clearMode = ZCAMERA::ClearScene;
            camera->SetCameraRoot(g_pSysInterface->m_engine->GeomPtrToRef(background->Parent()));
            g_pSysInterface->m_currentRender->AddCamera(camera, 500.0f);
            GetSystem()->GetCamera()->m_flags |= ZCAMERA::SkipClear;
        }
    }
}

void CInventoryMenu::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("InventoryMenu");
}

int CInventoryMenu::Command(unsigned short message, void* data)
{
    if (message == m_msgEnableAvailable)
    {
        if (m_consoleNavigation)
        {
            FocusControl(m_availableFocus);
        }
        HighlightAvailable();
        RefreshItemView();
        m_listFocus = true;
    }
    else if (message == m_msgEnableEquipped)
    {
        if (m_consoleNavigation)
        {
            FocusControl(m_equippedControls[0]);
        }
        HighlightEquipped();
        RefreshItemView();
        m_listFocus = true;
    }
    else if (message == m_msgDisableFocus)
    {
        if (!m_firstFrame)
        {
            ClearHighlights(489);
        }
    }
    else if (message == m_msgWpnControlOn)
    {
        ClearHighlights(498);
        m_weaponControl = true;
    }
    else if (message == m_msgWpnControlOff)
    {
        HighlightAvailable();
        m_listFocus = true;
        m_weaponControl = false;
        m_details.EnableMouse(false);
    }

    if (message == m_msgSetAbsAvailable)
    {
        m_details.EnableMouse(false);
        if (data)
        {
            m_highlightAvailable = true;
            m_highlightEquipped = false;
            m_equippedActive = false;
            m_availableActive = true;
            int index = *static_cast<int*>(data);
            m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTFOCUSNUM", 521), &index);
            RefreshItemView();
        }
    }
    else if (message == m_msgSetAbsEquipped)
    {
        m_details.EnableMouse(false);
        if (data && m_equippedCount)
        {
            m_highlightAvailable = false;
            m_highlightEquipped = true;
            m_equippedActive = true;
            m_availableActive = false;
            int index = *static_cast<int*>(data);
            m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTFOCUSNUM", 536), &index);
            RefreshItemView();
        }
    }
    else if (message == m_msgContinue)
        CloseSelection();
    else if (message == m_msgUp)
    {
        m_geom->SendCommand(m_active, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTDOWN", 548), 0);
        RefreshItemView();
    }
    else if (message == m_msgDown)
    {
        m_geom->SendCommand(m_active, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTUP", 554), 0);
        RefreshItemView();
    }
    else if (message == m_msgEquip)
    {
        if (m_availableActive && m_highlightAvailable)
            EquipItem();
    }
    else if (message == m_msgDrop)
    {
        if (m_equippedActive && m_highlightEquipped)
            UnEquipItem();
    }
    return 0;
}

void CInventoryMenu::FrameUpdate()
{
    if (m_firstFrame)
    {
        m_firstFrame = false;
        UpdateAvailableList();
        bool highlight = false;
        m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 581), &highlight);
        m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTOPEN", 582), &highlight);
        HighlightAvailable();
        m_details.OpenItemView();
        RefreshItemView();
        m_listFocus = true;
    }
    if (m_sound)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (sound && sound->m_duration <= 0.01)
        {
            g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_exit);
            m_sound = 0;
        }
    }
    if (m_listFocus && (g_pSysInterface->m_actions->CheckAction("SelectNext", 0) ||
        g_pSysInterface->m_actions->CheckAction("SelectBackward", 0) ||
        g_pSysInterface->m_actions->CheckAction("IS_KeyArrowDown", 0)))
    {
        m_geom->SendCommand(m_active, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTUP", 604), 0);
        RefreshItemView();
    }
    if (m_listFocus && (g_pSysInterface->m_actions->CheckAction("SelectPrev", 0) ||
        g_pSysInterface->m_actions->CheckAction("SelectForward", 0) ||
        g_pSysInterface->m_actions->CheckAction("IS_KeyArrowUp", 0)))
    {
        m_geom->SendCommand(m_active, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTDOWN", 609), 0);
        RefreshItemView();
    }
    if (!m_listFocus && (g_pSysInterface->m_actions->CheckAction("SelectPrev", 0) ||
        g_pSysInterface->m_actions->CheckAction("SelectForward", 0) ||
        g_pSysInterface->m_actions->CheckAction("IS_KeyArrowUp", 0)))
    {
        FocusControl(m_availableFocus);
        HighlightAvailable();
        RefreshItemView();
        m_listFocus = true;
    }
    if (g_pSysInterface->m_actions->CheckAction("IS_Toggle", 0))
    {
        SwapActive();
        RefreshItemView();
    }
    if (m_weaponControl)
    {
        if (g_pSysInterface->m_actions->CheckAction("IS_EquipHold", 0))
            m_details.EnableMouse(true);
        else
            m_details.EnableMouse(false);
    }
    if (m_listFocus && m_availableActive)
    {
        if (g_pSysInterface->m_useGameController)
        {
            if (g_pSysInterface->m_actions->CheckAction("IS_Equip", 0))
                EquipItem();
        }
        else if (g_pSysInterface->m_actions->CheckAction("IS_EquipEnter", 0))
            EquipItem();
        if (g_pSysInterface->m_actions->CheckAction("IS_Right", 0))
        {
            SwapActive();
            RefreshItemView();
        }
        if (g_pSysInterface->m_actions->CheckAction("IS_Left", 0))
        {
            m_listFocus = false;
            FocusControl(m_continueButton);
        }
    }
    else if (m_listFocus && m_equippedActive)
    {
        if (g_pSysInterface->m_useGameController)
        {
            if (g_pSysInterface->m_actions->CheckAction("IS_Equip", 0) ||
                g_pSysInterface->m_actions->CheckAction("IS_DropItem", 0))
                UnEquipItem();
        }
        else if (g_pSysInterface->m_actions->CheckAction("IS_DropItem", 0) ||
            g_pSysInterface->m_actions->CheckAction("IS_EquipEnter", 0))
            UnEquipItem();
        if (g_pSysInterface->m_actions->CheckAction("IS_Left", 0))
        {
            SwapActive();
            RefreshItemView();
        }
        if (g_pSysInterface->m_actions->CheckAction("IS_Right", 0))
        {
            m_listFocus = false;
            FocusControl(m_missionsButton);
        }
    }
    if (m_consoleNavigation && g_pSysInterface->m_actions->CheckAction("Triangle", 0))
    {
        g_pSysInterface->m_engine->PopScene();
        MYSTR previous;
        ReturnFromInventory(previous);
    }
    m_details.UpdateItemView();
}

void CInventoryMenu::SwapActive()
{
    if (m_equippedCount > 0 || m_equippedActive)
    {
        m_highlightAvailable = !m_highlightAvailable;
        m_highlightEquipped = !m_highlightEquipped;
        m_availableActive = !m_availableActive;
        m_equippedActive = !m_equippedActive;
        m_active = m_availableActive ? m_available : m_equipped;
        m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", 710), 0);
        m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTHIGHLIGHT", 711), 0);
        ZWINGROUP* focus;
        if (m_availableActive)
            focus = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_availableFocus));
        else
            focus = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_equippedControls[0]));
        GetSystem()->SetFocusedControl(focus);
    }
    else if (!m_equippedCount && m_availableActive)
    {
        FocusControl(m_continueButton);
    }
}

static inline ZItemTemplate* EntryTemplate(SEntry* entry)
{
    return static_cast<ZItemTemplate*>(g_pSysInterface->m_engine->GeomRefToPtr(entry->ref));
}

void CInventoryMenu::EquipItem()
{
    SEntry* entry;
    m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTGETSELECTED", 737), &entry);
    if (!entry)
        return;
    bool large = IsLarge(entry);
    bool smg = IsSMG(entry);
    if (HasItem(entry) || (large && m_hasLarge) || (smg && m_hasSMG))
    {
        m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_enter);
        return;
    }
    g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_equip);
    if (large)
        m_hasLarge = true;
    if (smg)
        m_hasSMG = true;
    m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTADDENTRY", 750), entry);
    ZGEOM* item = EntryTemplate(entry);
    char* name = static_cast<char*>(g_pSysMem->NewWithRef(strlen(objectName(item)) + 1));
    strcpy(name, objectName(item));
    unsigned int ref = ConvPtr(name);
    REFTAB* selected = &m_selected;
    selected->Add(ref);
    ++m_equippedCount;
    RefreshItemView();
}

void CInventoryMenu::UnEquipItem()
{
    SEntry* entry;
    m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTGETSELECTED", 772), &entry);
    if (entry && strcmp(entry->text, "Nothing"))
    {
        unsigned int ref = HasItem(entry);
        if (ref)
        {
            g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_unEquip);
            char* name = static_cast<char*>(ResolveReference(ref));
            REFTAB* selected = &m_selected;
            selected->Remove(ref);
            delete[] name;
            if (IsLarge(entry))
                m_hasLarge = false;
            if (IsSMG(entry))
                m_hasSMG = false;
            m_geom->SendCommand(m_active, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTREMOVEENTRY", 787), entry);
            if (!--m_equippedCount)
                SwapActive();
            RefreshItemView();
        }
    }
}

void CInventoryMenu::HighlightAvailable()
{
    m_highlightAvailable = true;
    m_highlightEquipped = false;
    m_availableActive = true;
    m_equippedActive = false;
    m_active = m_available;
    HighlightLists(true, false, 804);
}

void CInventoryMenu::HighlightEquipped()
{
    if (m_equippedCount > 0)
    {
        m_highlightAvailable = false;
        m_highlightEquipped = true;
        m_availableActive = false;
        m_equippedActive = true;
        m_active = m_equipped;
        HighlightLists(false, true, 818);
    }
    else
        HighlightAvailable();
}

void CInventoryMenu::CloseSelection()
{
    CSaveInv save;
    save.ClearLoadout();
    SEntry* entry;
    m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", 833), &entry);
    m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLOSE", 834), &entry);
    m_availableActive = false;
    m_equippedActive = false;
    g_pSysInterface->m_actions->RemoveActionMap("InventoryMenu");
    // Earlier Windows stores Count() in the global NumSelectedWeapons
    // value. Retail and SLUS (0x1d5100) retain only the query.
    REFTAB* list = &m_selected;
    list->Count();
    REFTAB* selected = &m_selected;
    if (selected)
    {
        RefRun run;
        REH2_FOR_EACH_REF(selected, run, ref)
        {
            char* name = static_cast<char*>(ResolveReference(ref));
            ZItemWeapon* weapon = static_cast<ZItemWeapon*>(FindWeapon(name));
            if (!weapon)
                continue;
            if (striwcmp(name, "CloseCombat*") || !striwcmp(name, "*ChloroForm"))
            {
                ZItemTemplateWeapon* type = static_cast<ZItemTemplateWeapon*>(weapon->GetItemTemplate());
                if (type && type->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
                {
                    ZItemTemplateAmmo* ammo = type->GetAmmoTemplate(0);
                    if (ammo)
                    {
                        char* ammoName = new char[strlen(objectName(ammo)) + 1];
                        strcpy(ammoName, objectName(ammo));
                        int count = InventoryAmmo::Count(name, weapon->GetProjectilesPerMagazine(),
                            InventoryAmmo::EquipmentMenu);
                        save.AddAmmo(ammoName, count, true);
                        delete[] ammoName;
                    }
                }
            }
            save.SelectWeapon(name, false);
        }
    }
    m_details.CloseItemView();
    char* nextScene = g_pSysInterface->m_engine->GetGlobalCom()->GetVal("strNextScene");
    g_pSysInterface->m_engine->PopScene();
    g_pSysInterface->m_engine->PushScene(nextScene);
}

unsigned int CInventoryMenu::HasItem(SEntry* entry)
{
    ZGEOM* item = EntryTemplate(entry);
    const char* name = objectName(item);
    REFTAB* selected = &m_selected;
    if (selected)
    {
        RefRun run;
        REH2_FOR_EACH_REF(selected, run, ref)
        {
            char* current = static_cast<char*>(ResolveReference(ref));
            if (!stricmp(current, name))
                return ref;
        }
    }
    return 0;
}

bool CInventoryMenu::IsLarge(SEntry* entry)
{
    ZItemTemplate* type = EntryTemplate(entry);
    if (type)
        return (type->GetItemSize() == ZItemTemplate::Large) ? true : false;
    return false;
}

bool CInventoryMenu::IsSMG(SEntry* entry)
{
    ZGEOM* item = EntryTemplate(entry);
    if (item)
        return InventoryAmmo::IsSubmachineGun(objectName(item)) ? true : false;
    return false;
}

void CInventoryMenu::UpdateAvailableList()
{
    m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLEAR", 944), 0);
    m_geom->SendCommand(m_equipped, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTCLEAR", 945), 0);
    ZGROUP* weapons = WeaponsGroup();
    // The same scratch entry is passed to the list for every choice.
    SEntry* entry = new SEntry;
    CSaveInv save;
    int count = save.GetNrChooseable();
    for (int i = 0; i < count; ++i)
    {
        MYSTR weapon = save.GetChooseable(i);
        ZGEOM* item = weapons->FindGeom(weapon, 0);
        if (item)
        {
            const char* name = objectName(item);
            MYSTR text;
            if (item->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
            {
                entry->ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
                if (name && strlen(name))
                {
                    text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/ShortNames", name);
                    strncpy(entry->text, text, 64);
                }
                entry->priority = 0;
                m_geom->SendCommand(m_available, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTADDENTRY", 971), entry);
                ++m_availableCount;
            }
        }
    }
}

void CInventoryMenu::RefreshItemView()
{
    SEntry* entry = 0;
    m_geom->SendCommand(m_active, REH2_REGISTER_MESSAGE("MSG_SCROLLLISTGETSELECTED", 981), &entry);
    if (entry)
    {
        ZGEOM* type = EntryTemplate(entry);
        ZItem* item = FindWeapon(objectName(type));
        if (HasItem(entry))
        {
            m_details.ShowEquipped(true);
            m_details.RefreshItemView(item);
        }
        else
        {
            m_details.ShowEquipped(false);
            m_details.RefreshItemView(item);
        }
    }
    else
        m_details.RefreshItemView(0);
}

ZItem* CInventoryMenu::FindWeapon(const char* name)
{
    REFTAB* inventory = &m_inventory;
    if (inventory)
    {
        RefRun run;
        REH2_FOR_EACH_REF_PTR(inventory, run, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(*ref);
            ZItemTemplate* type = item->GetItemTemplate();
            if (!strcmp(name, objectName(type)))
                return item;
        }
    }
    return 0;
}
