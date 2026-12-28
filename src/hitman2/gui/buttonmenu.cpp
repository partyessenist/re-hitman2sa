#include "hitman2/gui/MainMenu.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/zwindows/controlstate.h"
#include "hitman2/gui/menu_position_inline.h"
#include "hitman2/gui/gfxhandler_hitman2.h"
#include "engine/system/cconfiguration.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zscrollarea.h"
#include "engine/zwindows/zlineobj.h"
#include "engine/zwindows/zpanel.h"
#include "hitman2/gui/interface_text_inline.h"
#include "engine/zstdlib/ccom.h"
#include "engine/system/actionmapdefinition.h"
#include "engine/system/module_debug.h"
#include "engine/system/newwithref.h"
#include "hitman2/action_names_inline.h"
#include <string.h>

// The Windows action binding helpers, row type and member names are provisional.
struct ButtonAction
{
    const char* action;
    const char* label;
};

static const ButtonAction buttonActions[] = {
    {"MoveUp", "MoveForward"},
    {"MoveDown", "MoveBackward"},
    {"MoveRight", "MoveRight"},
    {"MoveLeft", "MoveLeft"},
    {"Run", "Run"},
    {"RunToggle", "RunToggle"},
    {"Crouch", "Crouch"},
    {"Sneak", "Sneak"},
    {"LeanOutLeft", "LeanLeft"},
    {"LeanOutRight", "LeanRight"},
    {"FireWeapon", "FireWeapon"},
    {"ReloadWeapon", "ReloadWeapon"},
    {"DropItem", "Drop"},
    {"IS_OpenSelection", "Inventory"},
    {"AS_OpenSelection", "Action"},
    {"QI_OpenQuickInv", "QuickInventory"},
    {"CloseCombat", "CycleCloseCombat"},
    {"Pistols", "CyclePistols"},
    {"SMG", "CycleSMG"},
    {"Rifles", "CycleRifles"},
    {"Binoculars", "CycleBinocular"},
    {"Nightvision", "CycleNVG"},
    {"Lockpick", "CycleLockpick"},
    {"Map", "ShowMap"},
    {"Briefing", "ShowBriefing"},
    {"ToggleCamera", "ToggleCamera"},
    {"SniperZoomIn", "ZoomIn"},
    {"SniperZoomOut", "ZoomOut"},
};

#pragma pack(push, 1)
class ButtonBinding
{
public:
    ButtonBinding(ZScrollArea*, const ButtonAction*, CConfiguration*, ZGEOM*, int, CHM2Button*);
    ButtonBinding(ZScrollArea*, const ButtonAction*, CConfiguration*, ZLoadGame*);
    void Save(ZSaveGame*);
    int GetInputs(SInput**);
    bool GetMapping(SActionOverride*);
    void Update();
    const ButtonAction* GetAction() const { return m_action; }

    const ButtonAction* m_action;
    CConfiguration* m_configuration;
    CHM2Button* m_button;
    ZCHAROBJ* m_labels[4];
};

class CButtonMenu : public CMenuWindow
{
public:
    CButtonMenu();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load3();
    virtual void FrameUpdate();
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnCommand(unsigned int command);
    virtual bool OnKeyUp(unsigned int key);
    virtual bool OnKeyDown(unsigned int key);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual bool OnFocusChanged(unsigned int previous, unsigned int current);

    void ReadInputs(DBREAD& input);
    void AllocateInputBuffers();
    void PositionList();
    void CreateList();
    void CreateDialog();
    void EnableControls(bool enable);
    void OpenDialog();
    void CloseDialog();
    void ReadButtons();
    void ClearNode(int node);
    void SetAliases(const char* action, int* nodes);
    void ResetBindings();
    bool Scroll(int rows);
    bool CanScrollDown();
    bool CanScrollUp();

    enum { RowHeight = 20 };

    unsigned int m_scrollUp;
    unsigned int m_scrollDown;
    ZPANEL* m_dialog;
    ZLINEOBJ* m_prompt;
    REFTAB32 m_keys;
    LINKREFTAB m_bindings;
    REFTAB32 m_buttons;
    ZScrollArea* m_scroll;
    ZGROUP* m_group;
    CConfiguration* m_configuration;
    char* m_first;
    char* m_second;
    unsigned int m_nodeCount;
    unsigned int m_command;
    unsigned int m_key;
    int m_focus;
    int m_lastFocus;
    int m_firstButton;
    int m_secondButton;
    int m_thirdButton;
    unsigned int m_selectionBar;
    int m_previous;
    float m_pos[2];
    float m_dimensions[2];
    bool m_buffer;
    bool m_inList;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_ButtonMenu_ClassInfo(
    "ZWINDOW_ButtonMenu", sizeof(CButtonMenu), 0, "ButtonMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CButtonMenu>::AllocOne);

static const char* buttonAliases[] = {
    "CameraUp", "1stpCameraUp", 0,
    "CameraDown", "1stpCameraDown", 0,
    "CameraRight", "1stpTurnRight", 0,
    "CameraLeft", "1stpTurnLeft", 0,
    "SniperZoomIn", "BinocularsZoomIn", "CameraDistanceZoomIn", 0,
    "SniperZoomOut", "BinocularsZoomOut", "CameraDistanceZoomOut", 0,
    "LeanOutLeft", "LeanOutLeftShoot", 0,
    "LeanOutRight", "LeanOutRightShoot", 0,
    "MoveUp", "SelectForward", 0,
    "MoveDown", "SelectBackward", 0,
    "MoveRight", "SelectRight", 0,
    "MoveLeft", "SelectLeft", 0,
    "DropItem", "IS_DropItem", 0,
    "IS_OpenSelection", "IS_CloseSelection", 0,
    "AS_OpenSelection", "AS_CloseSelection", "CloseKHole", "DoAction", "AS_OpenSelection", 0,
    "Map", "OverrideMap", 0,
};

SInputActionDefinition ZActionMapActionsButtonmenu[] = {
    {"ScrollUp", ActionActivation::Tap, "M_WHEEL_DOWN", "0", 0, 0, 0},
    {"ScrollDown", ActionActivation::Tap, "M_WHEEL_UP", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(Buttonmenu, false)

int __fastcall ButtonNodeCode(int node)
{
    int i = 0;
    SInputList* list = g_pSysInterface->m_inputLists;
    for (; list; ++i, ++list)
    {
        if (list->lNodeOffset <= node && list->lNodeOffset + list->lLen > node)
            return (i << 16) + node - list->lNodeOffset;
    }
    return -1;
}

int __fastcall ButtonNodeFromName(const char* name, int length)
{
    return FindInputNode(name, length);
}

int __fastcall ParseButtonNodes(const char* text, int* nodes)
{
    return ParseInputNames(text, nodes, ButtonNodeFromName);
}

ButtonBinding::ButtonBinding(ZScrollArea* parent, const ButtonAction* action,
    CConfiguration* configuration, ZGEOM* selectionBar, int id, CHM2Button* button)
{
    m_action = action;
    m_configuration = configuration;
    m_button = button;
    CGfxHandlerHitman2* handler = static_cast<CGfxHandlerHitman2*>(parent->GetSystem()->GetGfxHandler());
    if (!m_button)
    {
        const char* text = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Buttons", action->label);
        m_button = handler->CreateTextButton(parent, text, id, WindowAlign::None, 500, 12, 0);
        m_button->HideRecursive(false);
        for (int i = 0; i < 4; ++i)
        {
            m_labels[i] = handler->CreateText(m_button, "");
            m_labels[i]->SetAlignment(WindowAlign::None);
        }
    }
    Update();
    if (selectionBar)
    {
        m_button->SetState(ControlState::Focused);
        m_button->SetState(ControlState::Normal);
    }
}

ButtonBinding::ButtonBinding(ZScrollArea*, const ButtonAction* action, CConfiguration* configuration,
    ZLoadGame* load)
{
    m_action = action;
    m_configuration = configuration;
    *load >> (ZGEOM*&)m_button;
    for (int i = 0; i < 4; ++i)
    {
        int ref;
        *load >> ref;
        m_labels[i] = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    }
}

void ButtonBinding::Save(ZSaveGame* save)
{
    *save << m_button;
    for (int i = 0; i < 4; ++i)
        *save << (int)g_pSysInterface->m_engine->GeomPtrToRef(m_labels[i]);
}

bool ButtonBinding::GetMapping(SActionOverride* mapping)
{
    SActionOverride* custom = m_configuration->GetKeyMapping(m_action->action, 0);
    if (custom)
    {
        *mapping = *custom;
        return true;
    }

    DefaultActionMaps groups;
    bool found = false;
    for (unsigned int i = 0; i < DefaultActionMaps::Count; ++i)
    {
        for (int j = 0; groups.maps[i][j]; ++j)
        {
            SInputActionDefinition* definitions = groups.maps[i][j]->GetActionDefinitions();
            for (int k = 0; definitions[k].pActionName; ++k)
            {
                SInputActionDefinition* def = &definitions[k];
                if (!stricmp(def->pActionName, m_action->action))
                {
                    mapping->iActionActivation = def->iActionActivation;
                    mapping->sActionName = m_action->action;
                    BindAction(mapping, def, ParseButtonNodes);
                    found = true;
                }
            }
            if (found)
                return true;
        }
    }
    return false;
}

void ButtonBinding::Update()
{
    m_button->GetSystem()->GetGfxHandler();
    SActionOverride mapping;
    if (!GetMapping(&mapping))
        return;
    int x = 300;
    for (int i = 0; i < 4; ++i)
    {
        if (mapping.dwButtonIncl[i] != -1)
        {
            // The Windows build destroys the MYSTR temporary before these label calls.
            char* name = g_pSysInterface->m_actions->GetButtonName(mapping.dwButtonIncl[i]);
            m_labels[i]->SetText(name);
            m_labels[i]->SetPos(x, 0, 0);
            m_labels[i]->SetType(ControlState::Text);
            m_labels[i]->Hide(!*name);
            x = m_labels[i]->m_pBaseGeom->Size()[0] * 2 + x + 10;
        }
        else
            m_labels[i]->Hide(true);
    }
}

static SInput* __fastcall ButtonInput(unsigned int code)
{
    unsigned int device = BindingDevice(code);
    // The Windows build leaves the list unset for unknown devices.
    SInput* list;
    if (device == InputBinding::RawNode)
    {
        code = BindingIndex(code);
        int n = 0;
        while ((list = g_pSysInterface->m_actions->GetInputList(n++)) != 0)
        {
            for (int i = 0; list[i].pName; ++i)
                if (!code--)
                    return &list[i];
            --code;
        }
        return 0;
    }
    if (device == InputBinding::Keyboard)
        list = g_pSysInterface->m_actions->GetInputList(0);
    else if (device == InputBinding::Mouse)
        list = g_pSysInterface->m_actions->GetInputList(1);
    else if (device == InputBinding::GameController)
        list = g_pSysInterface->m_actions->GetInputList(2);
    int i = 0;
    code = BindingIndex(code);
    for (; list[i].pName; ++i)
        if (!code--)
            return &list[i];
    return 0;
}

int ButtonBinding::GetInputs(SInput** inputs)
{
    SActionOverride mapping;
    if (GetMapping(&mapping))
    {
        int i;
        for (i = 0; i < 4; ++i)
        {
            if (mapping.dwButtonIncl[i] == -1)
                break;
            SInput* key = ButtonInput(mapping.dwButtonIncl[i]);
            if (!key)
                break;
            inputs[i] = key;
        }
        return i;
    }
    return 0;
}

CButtonMenu::CButtonMenu()
    : m_bindings(32, 0), m_scroll(0), m_group(0),
      m_first(0), m_second(0), m_command(0), m_key(0)
{
}

void CButtonMenu::ReadInputs(DBREAD& input)
{
    m_scrollUp = (unsigned int)input;
    m_scrollDown = (unsigned int)input;
    m_selectionBar = (unsigned int)input;
    SetFadeOutGroup((unsigned int)input);
    AllocateInputBuffers();
    m_geom->Hide(true);
    m_configuration = g_pSysInterface->GetConfiguration();
}

inline void CButtonMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInputs(input);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapButtonmenuInstance, "Buttonmenu", 0);
}

void CButtonMenu::AllocateInputBuffers()
{
    m_nodeCount = g_pSysInterface->m_actions->GetNodeCount();
    m_first = new char[m_nodeCount * 2];
    m_second = m_first + m_nodeCount;
}

void CButtonMenu::End()
{
    if (m_first)
        delete[] m_first;
    m_first = 0;
    REFTAB* bindings = &m_bindings;
    if (bindings)
    {
        RefRun run;
        bindings->RunInitNxtRef(&run);
        for (unsigned int ref = bindings->RunNxtRef(&run); run._RunPtr; ref = bindings->RunNxtRef(&run))
        {
            delete static_cast<ButtonBinding*>(ResolveReference(ref));
            bindings->RunDelRef(&run);
        }
    }
    g_pSysInterface->m_actions->RemoveActionMap("Buttonmenu");
}

void CButtonMenu::Init2()
{
    CreateList();
    CreateDialog();
    Scroll(0);
}

bool CButtonMenu::Save(ZSaveGame* save)
{
    if (!CMenuWindow::Save(save))
        return false;
    *save << m_dialog;
    *save << m_prompt;
    *save << m_scroll;
    *save << m_group;
    *save << m_focus;
    *save << m_lastFocus;
    *save << m_firstButton;
    *save << m_secondButton;
    *save << m_thirdButton;
    *save << m_previous;
    *save << m_inList;
    *save << m_buttons;
    REFTAB* bindings = &m_bindings;
    if (bindings)
    {
        RefRun run;
        bindings->RunInitNxtRef(&run);
        for (unsigned int ref = bindings->RunNxtRef(&run); run._RunPtr; ref = bindings->RunNxtRef(&run))
        {
            ButtonBinding* binding = static_cast<ButtonBinding*>(ResolveReference(ref));
            binding->Save(save);
        }
    }
    save->Add(m_pos, 16);
    return true;
}

bool CButtonMenu::Load(ZLoadGame* load)
{
    int index = 0;
    if (!CMenuWindow::Load(load))
        return false;
    ReadInputs(*GetInput());
    *load >> (ZGEOM*&)m_dialog;
    *load >> (ZGEOM*&)m_prompt;
    *load >> (ZGEOM*&)m_scroll;
    *load >> (ZGEOM*&)m_group;
    *load >> m_focus;
    *load >> m_lastFocus;
    *load >> m_firstButton;
    *load >> m_secondButton;
    *load >> m_thirdButton;
    *load >> m_previous;
    *load >> m_inList;
    *load >> m_buttons;
    REFTAB* buttons = &m_buttons;
    if (buttons)
    {
        RefRun run;
        buttons->RunInitNxtRef(&run);
        for (unsigned int ref = buttons->RunNxtRef(&run); run._RunPtr; ref = buttons->RunNxtRef(&run))
        {
            g_pSysInterface->m_engine->GeomRefToPtr(ref);
            ButtonBinding* binding = new ButtonBinding(m_scroll, &buttonActions[index], m_configuration, load);
            unsigned int id = ConvPtr(binding);
            REFTAB* bindings = &m_bindings;
            bindings->Add(id);
            ++index;
        }
    }
    load->Get(m_pos, 16);
    return true;
}

void CButtonMenu::Load3()
{
    CMenuWindow::Load3();
    PositionList();
}

inline bool CButtonMenu::CanScrollUp()
{
    return (int)m_scroll->m_scroll > 0;
}

inline bool CButtonMenu::CanScrollDown()
{
    int height = m_scroll->GetContentHeight();
    if ((int)CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround"))
        height = 559;
    return (int)m_scroll->m_scroll + m_scroll->GetHeight() < height - 1;
}

void CButtonMenu::FrameUpdate()
{
    if (m_fade != 1.0f)
    {
        CMenuWindow::FrameUpdate();
        Activate(EventType::FrameUpdate);
    }
    if (m_key)
        ReadButtons();
    else
    {
        if (g_pSysInterface->m_actions->CheckAction("ScrollUp", 0))
        {
            if (CanScrollDown())
                Scroll(1);
        }
        if (g_pSysInterface->m_actions->CheckAction("ScrollDown", 0))
        {
            if (CanScrollUp())
                Scroll(-1);
        }
        if (m_buffer)
            memcpy(m_first, g_pSysInterface->m_actions->GetNodeValues(), m_nodeCount);
        else
            memcpy(m_second, g_pSysInterface->m_actions->GetNodeValues(), m_nodeCount);
    }
    m_buffer = !m_buffer;
}

void CButtonMenu::PositionList()
{
    m_pos[0] = ((g_pSysInterface->m_displayWidth - m_scroll->GetWidth()) >> 1) - 4;
    float offset[3] = { GetSystem()->m_widthScale * m_pos[0] - m_pos[0], 0, 0 };
    m_scroll->Parent()->SetPos(offset);
    ZGEOM* buttons = m_geom->FindGeom("BottomButtons", 0);
    if (buttons)
    {
        m_pos[1] = buttons->m_pBaseGeom->Pos()[1] + 2.0f;
        SetMenuPosition(m_scroll, m_pos[0], m_pos[1], 0);
    }
    m_scroll->SetDimensions(m_dimensions);
}

void CButtonMenu::CreateList()
{
    m_group = static_cast<ZGROUP*>(m_geom->FindGeom("SubWindow", 0));
    m_scroll = static_cast<ZScrollArea*>(m_group->FindGeom("ScrollArea", 0));
    m_pos[0] = m_scroll->m_pBaseGeom->Pos()[0];
    m_pos[1] = m_scroll->m_pBaseGeom->Pos()[1];
    m_pos[0] = ((g_pSysInterface->m_displayWidth - m_scroll->GetWidth()) >> 1) - 4;
    m_pos[1] = (g_pSysInterface->m_displayHeight - m_scroll->GetHeight()) >> 1;
    float center[3], size[3];
    m_geom->CalcRealCenSize(center, size);
    m_dimensions[0] = m_scroll->GetWidth();
    m_dimensions[1] = m_scroll->GetHeight();
    PositionList();
    m_scroll->Hide(true);
    m_group->Hide(true);

    ZGEOM* selectionBar = g_pSysInterface->m_engine->GeomRefToPtr(m_selectionBar);
    CHM2Button* previous = 0;
    int i = 0;
    int y = -1;
    for (; i < (int)(sizeof(buttonActions) / sizeof(*buttonActions)); ++i, y += RowHeight)
    {
        // The list creation path allocates referenced storage, unlike Load.
        ButtonBinding* binding = AllocateWithRef<ButtonBinding>();
        new (binding) ButtonBinding(m_scroll, &buttonActions[i], m_configuration, selectionBar, i + 1, 0);
        unsigned int id = ConvPtr(binding);
        REFTAB* bindings = &m_bindings;
        bindings->Add(id);
        CHM2Button* button = binding->m_button;
        REFTAB* buttons = &m_buttons;
        buttons->Add(g_pSysInterface->m_engine->GeomPtrToRef(button));
        // Windows retains both HitmanGround branches with identical positions.
        if ((int)CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround"))
            SetMenuPosition(button, 0, y, 0);
        else
            SetMenuPosition(button, 0, y, 0);
        if (previous)
        {
            previous->SetNextFocus(button, FOCUS_DOWN);
            button->SetNextFocus(previous, FOCUS_UP);
        }
        else
            m_focus = g_pSysInterface->m_engine->GeomPtrToRef(button);
        previous = button;
    }

    m_lastFocus = g_pSysInterface->m_engine->GeomPtrToRef(m_geom->GetDefaultFocus());
    ZCONTROL* first = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_lastFocus));
    ZCONTROL* second = first->GetNextFocus(FOCUS_LEFT);
    if (!second)
        second = first->GetNextFocus(FOCUS_RIGHT);
    if (!second)
        second = first->GetNextFocus(FOCUS_UP);
    ZCONTROL* third = second->GetNextFocus(FOCUS_UP);
    m_firstButton = g_pSysInterface->m_engine->GeomPtrToRef(first);
    m_secondButton = g_pSysInterface->m_engine->GeomPtrToRef(second);
    m_thirdButton = g_pSysInterface->m_engine->GeomPtrToRef(third);
}

void CButtonMenu::CreateDialog()
{
    ZWinGfxHandler* handler = GetSystem()->GetGfxHandler();
    const char* text = GetInterfaceText("PressButton");
    m_dialog = static_cast<ZPANEL*>(m_geom->CreateGeom("Dialog", "ZPANEL", false, true));
    m_prompt = handler->CreateMultiLineText(m_dialog, text, 260);
    m_prompt->SetAlignment(WindowAlign::CenterX | WindowAlign::Top);
    m_prompt->SetColor(0u);
    m_prompt->Hide(false);
    handler->CreateFrame(m_dialog, 300, 100, ZWinGfxHandler::FrameBackLight);
    handler->CreateFrame(m_dialog, 300, 100, ZWinGfxHandler::FrameBorder);
    m_dialog->Hide(true);
}

inline bool CButtonMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case 1004:
        ResetBindings();
        // fall through
    case 1000:
        if (!g_pSysInterface->m_disableOptions)
        {
            m_configuration->Save();
            m_configuration->Load();
        }
        GetSystem()->PopWindow();
        break;
    case 1001:
        ResetBindings();
        g_pSysInterface->GetConfiguration()->Load();
        g_pSysInterface->GetConfiguration()->Apply();
        GetSystem()->PopWindow();
        break;
    case ScrollUpCommand:
        Scroll(-1);
        break;
    case ScrollDownCommand:
        Scroll(1);
        break;
    default:
        m_command = command;
        OpenDialog();
        m_key = 0;
        break;
    }
    return true;
}

void CButtonMenu::EnableControls(bool enable)
{
    if (!enable)
        m_previous = g_pSysInterface->m_engine->GeomPtrToRef(GetSystem()->GetFocusedControl());

    REFTAB* buttons = &m_buttons;
    if (buttons)
    {
        RefRun run;
        buttons->RunInitNxtRef(&run);
        for (unsigned int ref = buttons->RunNxtRef(&run); run._RunPtr; ref = buttons->RunNxtRef(&run))
        {
            ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (enable)
                control->Enable();
            else
                control->Disable();
        }
    }

    ZCONTROL* first = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_firstButton));
    ZCONTROL* second = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_secondButton));
    ZCONTROL* third = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_thirdButton));
    if (enable)
    {
        if (first)
            first->Enable();
        if (second)
            second->Enable();
        if (third)
            third->Enable();
    }
    else
    {
        if (first)
            first->Disable();
        if (second)
            second->Disable();
        if (third)
            third->Disable();
    }
    if (enable)
    {
        ZWINDOWS* system = GetSystem();
        system->SetFocusedControl(static_cast<ZWINGROUP*>(
            g_pSysInterface->m_engine->GeomRefToPtr(m_previous)));
    }
}

void CButtonMenu::OpenDialog()
{
    int x = ((int)(g_pSysInterface->m_displayWidth - m_geom->m_pBaseGeom->Pos()[0]) - 300) / 2;
    int y = ((int)(g_pSysInterface->m_displayHeight - m_geom->m_pBaseGeom->Pos()[1]) - 100) / 2;
    SetMenuPosition(m_dialog, x, y, 0);
    ZWINDOWS* system = GetSystem();
    float scale = system->m_widthScale;
    m_prompt->SetPos(scale * 150, 20, 80);
    m_prompt->RecalcMaxMin();
    EnableControls(false);
    m_dialog->Hide(false);
    GetSystem()->AddSubscriber(ZWM_KEY_DOWN | ZWM_KEY_UP, _evdata(0u), m_geom, 10.0f, false);
    memset(m_first, 0, m_nodeCount * 2);
    for (const ZBaseGeom* geom = m_scroll->m_pBaseGeom; geom; m_scroll->RecurGetNext(&geom))
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->SetAlpha(32);
}

void CButtonMenu::CloseDialog()
{
    EnableControls(true);
    GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN | ZWM_KEY_UP, _evdata(0u), m_geom);
    m_command = 0;
    m_key = 0;
    m_dialog->Hide(true);
    for (const ZBaseGeom* geom = m_scroll->m_pBaseGeom; geom; m_scroll->RecurGetNext(&geom))
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->SetAlpha(255);
}

bool CButtonMenu::OnKeyDown(unsigned int key)
{
    if (m_command)
    {
        REFTAB* keys = &m_keys;
        keys->Add(key);
        return true;
    }
    if (key == 9)
    {
        unsigned int ref = 0;
        ZWINGROUP* focus = GetSystem()->GetFocusedControl();
        if (focus)
            ref = g_pSysInterface->m_engine->GeomPtrToRef(focus);
        ZWINGROUP* next;
        if (m_inList)
        {
            REFTAB* buttons = &m_buttons;
            if (buttons->Find(ref))
                m_focus = ref;
            next = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_lastFocus));
            m_inList = false;
        }
        else
        {
            g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (ref && (ref == m_firstButton || ref == m_secondButton || ref == m_thirdButton))
                m_lastFocus = ref;
            next = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_focus));
            m_inList = true;
        }
        (char*)next->CalcTotalNameShort(true);
        GetSystem()->SetFocusedControl(next);
        return false;
    }
    return CMenuWindow::OnKeyDown(key);
}

void CButtonMenu::ClearNode(int node)
{
    SInput* input = ButtonInput(BindRawNode(node));
    int empty[4] = { -1, -1, -1, -1 };
    REFTAB* bindings = &m_bindings;
    if (bindings)
    {
        RefRun run;
        bindings->RunInitNxtRef(&run);
        for (unsigned int ref = bindings->RunNxtRef(&run); run._RunPtr; ref = bindings->RunNxtRef(&run))
        {
            ButtonBinding* binding = static_cast<ButtonBinding*>(ResolveReference(ref));
            SInput* inputs[4];
            unsigned int count = binding->GetInputs(inputs);
            for (unsigned int i = 0; i < count; ++i)
            {
                if (inputs[i] == input)
                {
                    m_configuration->AddKeyMapping(binding->m_action->action, true, 0, -1, -1, -1, -1);
                    binding->Update();
                    SetAliases(binding->m_action->action, empty);
                    break;
                }
            }
        }
    }
}

void CButtonMenu::ReadButtons()
{
    char* values = m_first;
    if (!m_buffer)
        values = m_second;
    int nodes[4] = { -1, -1, -1, -1 };
    unsigned int count = 0;
    for (unsigned int i = 0; i < m_nodeCount; ++i)
    {
        if (!values[i])
            continue;
        int code = ButtonNodeCode(i);
        unsigned int device = BindingDevice(code);
        if (device == InputBinding::Mouse && BindingIndex(code) >= 7 && BindingIndex(code) <= 10)
            continue;
        if (BindingDevice(code) == InputBinding::Keyboard && !i)
        {
            m_key = 0;
            CloseDialog();
            REFTAB* keys = &m_keys;
            keys->Clear();
            return;
        }
        (char*)g_pSysInterface->m_actions->GetButtonName(i);
        if (code != -1)
        {
            // Windows does not check the four-entry limit here.
            nodes[count++] = code;
            ClearNode(i);
        }
    }
    if (count > 0)
    {
        REFTAB* bindings = &m_bindings;
        ButtonBinding* binding = static_cast<ButtonBinding*>(ResolveReference(bindings->GetRefNr(m_command - 1)));
        SActionOverride mapping;
        mapping.sActionName = binding->GetAction()->action;
        mapping.bUseOriginalActivation = true;
        mapping.iActionActivation = 0;
        mapping.bSequence = false;
        mapping.bGroup = false;
        mapping.szActionMap = 0;
        mapping.dwButtonIncl[0] = nodes[0];
        mapping.dwButtonIncl[1] = nodes[1];
        mapping.dwButtonIncl[2] = nodes[2];
        mapping.dwButtonIncl[3] = nodes[3];
        mapping.pInclActionsNodes = 0;
        mapping.pExclActionsNodes = 0;
        memset(mapping.dwButtonExcl, -1, sizeof(mapping.dwButtonExcl));
        if (!stricmp(binding->GetAction()->action, "LeanOutLeft"))
            mapping.pExclActionsNodes = "LeanOutLeftShoot";
        else if (!stricmp(binding->GetAction()->action, "LeanOutRight"))
            mapping.pExclActionsNodes = "LeanOutRightShoot";
        m_configuration->AddKeyMapping(&mapping);
        SetAliases(binding->GetAction()->action, nodes);
        binding->Update();
        CloseDialog();
        REFTAB* keys = &m_keys;
        keys->Clear();
    }
    m_key = 0;
}

bool CButtonMenu::OnKeyUp(unsigned int key)
{
    REFTAB* keys = &m_keys;
    if (m_command)
    {
        if (keys->Find(key))
        {
            m_key = key + 1;
            return true;
        }
    }
    else
        keys->RemoveIfExists(key);
    return false;
}

void CButtonMenu::ResetBindings()
{
    REFTAB* bindings = &m_bindings;
    if (bindings)
    {
        RefRun run;
        bindings->RunInitNxtRef(&run);
        for (unsigned int ref = bindings->RunNxtRef(&run); run._RunPtr; ref = bindings->RunNxtRef(&run))
        {
            SActionOverride mapping;
            memset(&mapping, 0, sizeof(mapping));
            ButtonBinding* binding = static_cast<ButtonBinding*>(ResolveReference(ref));
            SActionOverride* custom = m_configuration->GetKeyMapping(binding->m_action->action, 0);
            if (!custom)
            {
                binding->Update();
                continue;
            }
            {
                m_configuration->RemoveKeyMapping(binding->m_action->action);
                if (binding->GetMapping(&mapping))
                    m_configuration->AddKeyMapping(&mapping);
                else
                    ModuleDebugBreak();
            }
            binding->Update();
        }
    }
    g_pSysInterface->GetConfiguration()->ApplyKeys();
}

void CButtonMenu::SetAliases(const char* action, int* nodes)
{
    for (unsigned int i = 0; i < sizeof(buttonAliases) / sizeof(*buttonAliases); ++i)
    {
        if (!stricmp(action, buttonAliases[i]))
        {
            const char** alias = &buttonAliases[i + 1];
            while (*alias)
            {
                m_configuration->AddKeyMapping(*alias, true, 0, nodes[0], nodes[1], nodes[2], nodes[3]);
                ++alias;
            }
            return;
        }
        ++i;
        while (buttonAliases[i])
            ++i;
    }
}

inline bool CButtonMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    CMenuWindow::OnWindowOpen(sender, opening);
    m_group->Hide(false);
    m_scroll->Hide(false);
    m_inList = false;
    GetSystem()->AddSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom, 10.0f, false);
    PositionList();
    g_pSysInterface->m_actions->ActivateMap("Buttonmenu");
    return false;
}

inline bool CButtonMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    m_group->Hide(true);
    m_scroll->Hide(true);
    GetSystem()->RemoveSubscriber(ZWM_FOCUS_CHANGED, _evdata(0u), m_geom);
    g_pSysInterface->GetConfiguration()->ApplyKeys();
    g_pSysInterface->m_actions->DeActivateMap("Buttonmenu");
    return false;
}

inline bool CButtonMenu::OnFocusChanged(unsigned int, unsigned int current)
{
    REFTAB* buttons = &m_buttons;
    if (!buttons->Find(current))
    {
        if (current && (current == m_firstButton || current == m_secondButton || current == m_thirdButton))
        {
            m_lastFocus = current;
            g_pSysInterface->m_engine->GeomRefToPtr(current);
            m_inList = false;
        }
        return false;
    }
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(current);
        if (!geom)
            return false;
        if (!geom->IsDerivedFrom(CHM2Button::TypeID))
            return false;
        {
            m_inList = true;
            m_focus = current;
            do
            {
                float pos[3];
                geom->m_pBaseGeom->GetPos(pos);
                int top = (int)m_scroll->m_scroll;
                int bottom = top + m_scroll->GetHeight();
                if (top - 4 > pos[1])
                {
                    if (!Scroll(-1))
                        break;
                }
                else if (pos[1] + 16 > bottom)
                {
                    if (!Scroll(1))
                        break;
                }
                else
                    break;
            } while (true);
        }
    }
    return false;
}

bool CButtonMenu::Scroll(int rows)
{
    if (m_command)
        return false;
    m_scroll->ScrollToAbs(m_scroll->m_scroll + rows * RowHeight, true);
    ZCONTROL* down = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_scrollDown));
    if (down && down->IsDerivedFrom(ZCONTROL::TypeID))
    {
        if (CanScrollDown())
            down->Enable();
        else
            down->Disable();
    }
    ZCONTROL* up = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(m_scrollUp));
    if (up && up->IsDerivedFrom(ZCONTROL::TypeID))
    {
        if (CanScrollUp())
            up->Enable();
        else
            up->Disable();
    }
    return true;
}
