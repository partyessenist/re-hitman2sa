#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\savemenu.cpp"

#include "hitman2/gui/MainMenu.h"
#include "engine/zwindows/winsys.h"
#include "hitman2/gui/errordialog.inl"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/ccom.h"

#include "engine/zwindows/zcontrol.h"
#include "engine/zwindows/zscrollarea.h"
#include "hitman2/gui/saveinv.h"
#include "engine/zstdlib/reftab_run.h"
#include "hitman2/characters/levelcontrol.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/system/sysfile.h"
#include "engine/enginedata/zsaveclass.h"
#include "engine/drawing/renderbase.h"
#include "hitman2/gui/confirmationdialog.h"
#include "hitman2/gui/menu_window_inline.h"
#include <stdlib.h>
#include <stddef.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

extern bool g_bLoadingOrSaving;

#pragma pack(push, 1)

// Provisional Windows-only class names.
class CSaveLoadMenu : public CMenuWindow, public ZSaveClass
{
public:
    CSaveLoadMenu();
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load2();
    virtual void End();
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual int Command(unsigned short message, void* data);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual bool OnCommand(unsigned int command);
    virtual bool OnFocusChanged(unsigned int previous, unsigned int current);
    virtual bool OnKeyDown(unsigned int key);
    virtual int FirstSlotOffset() = 0;
    virtual void ReadInput(DBREAD& input);
    virtual void FocusSlots();
    virtual void Save();
    bool RequestSave(unsigned int slot, bool);
    unsigned int SlotForControl(int id);
    void Scroll(int amount);
    void UpdatePage();
    void ReadHeaders();
    void ShowPage(int page);
    int HasSaveSpace();
    void ShowConfirmation(unsigned int command);
    void CloseConfirmation();
    void SetLabel(ZGROUP* group, const char* text);
    void ShowWaitDialog(const char* name);
    void ShowDialog(const char* name, bool error);

    // SlotForControl maps button 2 to the first visible row. The
    // save menu uses that row for a new file on its first page.
    enum { FirstSlotCommand = 2 };

    int m_page;
    REFTAB32 m_slots;
    REFTAB32 m_controls;
    // The .GMS slot list omits the buttons above and below it.
    REF m_slotAbove;
    REF m_slotBelow;
    REF m_scrollUp;
    REF m_scrollDown;
    REF m_firstSlot;
    REF m_firstControl;
    REF m_confirmationDialog;
    REF m_errorDialog;
    REF m_waitDialog;
    CHeader::HeaderData* m_headers;
    int m_count;
    unsigned int m_pendingCommand;
    int m_difficulty;
    unsigned int* m_slotNumbers;
    int m_nextSlot;
    unsigned short m_setDifficulty;
    bool m_focusSlots;
    bool m_blockCommands;
    unsigned int m_saveSlot;
};

class CSaveMenu : public CSaveLoadMenu
{
public:
    virtual int FirstSlotOffset() { return -1; }
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
};

class CLoadMenu : public CSaveLoadMenu
{
public:
    virtual int FirstSlotOffset() { return 0; }
    virtual bool OnCommand(unsigned int command);
    virtual void ReadInput(DBREAD& input);
    virtual void FocusSlots();
    REF m_fadeGroup;
};

class CDeleteMenu : public CSaveLoadMenu
{
public:
    virtual int FirstSlotOffset() { return 0; }
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual void FocusSlots();
    int m_oldPage;
    ZCONTROL* m_oldFocus;
};

// The Windows class name follows the registration string. SLUS uses a different menu.
class CLoadDifficultyMenu : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool OnCommand(unsigned int command);
    unsigned int m_next;
};

class CSaveErrorDialog : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load2();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);

    bool m_wasPaused;
    bool m_cameraActive;
    bool m_mouseVisible;
    bool m_setVisible;
    bool m_center;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_SaveMenu_ClassInfo(
    "ZWINDOW_SaveMenu", sizeof(CSaveMenu), 0, "SaveMenu", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSaveMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_LoadMenu_ClassInfo(
    "ZWINDOW_LoadMenu", sizeof(CLoadMenu), 0, "LoadMenu", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLoadMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_DeleteMenu_ClassInfo(
    "ZWINDOW_DeleteMenu", sizeof(CDeleteMenu), 0, "DeleteMenu", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CDeleteMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_LoadDifficultyMenu_ClassInfo(
    "ZWINDOW_LoadDifficultyMenu", sizeof(CLoadDifficultyMenu), 0, "LoadDifficultyMenu", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLoadDifficultyMenu>::AllocOne);

void CLoadDifficultyMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_next = input;
    m_geom->Hide(true);
}

bool CLoadDifficultyMenu::OnCommand(unsigned int command)
{
    if (command)
    {
        if (command > 0 && command <= 3)
        {
            // Slot +0x11c takes a receiver reference, then the message ID.
            m_geom->SendCommand(REH2_REGISTER_MESSAGE("LoadSaveSetDifficulty", 40), (unsigned short)command, 0);
            GetSystem()->PopWindow();
            GetSystem()->PushWindow(m_next);
        }
    }
    else
        GetSystem()->PopWindow();
    return false;
}

// ShowPage saves ESP immediately after the continue flag.
// The name of this Windows global is provisional.
void* g_saveMenuStack;

// IngameMenu writes this byte before opening its third destination.
bool g_menuCanContinue;

CSaveLoadMenu::CSaveLoadMenu()
    : m_headers(0), m_pendingCommand(-1), m_slotNumbers(0)
{
    m_setDifficulty = REH2_REGISTER_MESSAGE("LoadSaveSetDifficulty", 60);
}

void CSaveLoadMenu::ReadInput(DBREAD& input)
{
    input.GetRefTab(&m_slots);
    m_slotNumbers = new unsigned int[m_slots.Count()];
    m_slotAbove = input;
    m_slotBelow = input;
    m_scrollUp = input;
    m_scrollDown = input;
    input.GetRefTab(&m_controls);
    m_confirmationDialog = input;
    m_errorDialog = input;
    m_waitDialog = input;
    m_blockCommands = false;
}

void CSaveLoadMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ZGEOM* remaining = m_geom->FindGeom("Remaining", 0);
    if (remaining && remaining->IsDerivedFrom(ZCHAROBJ::TypeID))
        static_cast<ZCHAROBJ*>(remaining)->SetText("Dummy");
    m_geom->Hide(true);
    ReadInput(input);
    ScaleSubpositionsToAspect();
}

void CSaveLoadMenu::Load2()
{
    ReadInput(*GetInput());
}

void CSaveLoadMenu::End()
{
    if (m_slotNumbers)
        delete[] m_slotNumbers;
    if (m_headers)
        delete[] m_headers;
    m_slotNumbers = 0;
}

int CSaveLoadMenu::Command(unsigned short message, void* data)
{
    if (message == m_setDifficulty)
    {
        m_difficulty = (int)data;
        return 0;
    }
    return CMenuWindow::Command(message, data);
}

bool CSaveLoadMenu::Save(ZSaveGame* save)
{
    return CMenuWindow::Save(save);
}

bool CSaveLoadMenu::Load(ZLoadGame* load)
{
    return CMenuWindow::Load(load);
}

bool CSaveLoadMenu::OnKeyDown(unsigned int key)
{
    if (key == 9)
    {
        m_focusSlots = !m_focusSlots;
        ZGEOM* target;
        if (m_focusSlots)
            target = g_pSysInterface->m_engine->GeomRefToPtr(m_firstSlot);
        else
            target = g_pSysInterface->m_engine->GeomRefToPtr(m_firstControl);
        GetSystem()->SetFocusedControl(static_cast<ZWINGROUP*>(target));
        return false;
    }
    return CMenuWindow::OnKeyDown(key);
}

void CSaveLoadMenu::FocusSlots()
{
    m_focusSlots = true;
    m_firstSlot = m_slots.GetRefNr(0);
    m_firstControl = m_controls.GetRefNr(0);
    ReadHeaders();
    ShowPage(m_page);
    GetSystem()->SetFocusedControl(m_geom->GetDefaultFocus());
    m_blockCommands = false;
    ShowSelectButton(static_cast<ZCONTROL*>(m_geom->GetDefaultFocus()), true);
}

void CSaveLoadMenu::FrameUpdate()
{
    bool fading = false;
    if (m_fade != 1.0f)
        fading = true;
    CMenuWindow::FrameUpdate();
    if (fading && m_fade == 1.0f)
        FocusSlots();
}

bool CSaveLoadMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    CMenuWindow::OnWindowOpen(sender, opening);
    m_blockCommands = true;
    int index = 0;
    REFTAB* slots = &m_slots;
    if (slots)
    {
        RefRun it;
        slots->RunInitNxtRef(&it);
        for (unsigned int ref = slots->RunNxtRef(&it); it._RunPtr; ref = slots->RunNxtRef(&it))
        {
            ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (index)
            {
                SetLabel(control, g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", "AllLevels/Interface/PleaseWait"));
                control->Hide(true);
                control->Enable();
            }
            else
            {
                control->Hide(false);
                control->Enable();
                SetLabel(control, g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", "AllLevels/Interface/PleaseWait"));
                ++index;
            }
        }
    }
    g_pSysInterface->m_engine->GeomRefToPtr(m_scrollUp)->Hide(true);
    g_pSysInterface->m_engine->GeomRefToPtr(m_scrollDown)->Hide(true);
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZScrollArea::TypeID))
            geom->m_pExtraGeom->Hide(false);
    }
    ShowSelectButton(0, false);
    m_page = 0;
    ZGEOM* remaining = m_geom->FindGeom("Remaining", 0);
    if (remaining && remaining->IsDerivedFrom(ZCHAROBJ::TypeID))
    {
        unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "LevelControlCode");
        CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
        if (level)
        {
            int saves = level->RemainingSaves();
            char text[256];
            g_pSysInterface->BeforeFormat()->SPrintF(text,
                g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface", "SavesLeft"),
                saves);
            static_cast<ZCHAROBJ*>(remaining)->SetText(text);
        }
        else
            remaining->Hide(true);
    }
    return false;
}

bool CSaveLoadMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    m_blockCommands = false;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZScrollArea::TypeID))
            geom->m_pExtraGeom->Hide(true);
    }
    return false;
}

inline void CSaveLoadMenu::UpdatePage()
{
    // Both Windows callers read the virtual count twice before clamping.
    m_slots.Count();
    int last = m_count - m_slots.Count() - FirstSlotOffset();
    if (m_page >= last)
        m_page = last;
    if (m_page < 0)
        m_page = 0;
    ShowPage(m_page);
}

void CSaveLoadMenu::Scroll(int amount)
{
    m_page += amount;
    UpdatePage();
}

bool CSaveLoadMenu::OnFocusChanged(unsigned int previous, unsigned int current)
{
    if (current == m_slotAbove)
    {
        Scroll(-1);
        unsigned int ref = m_slots.GetRefNr(0);
        ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        GetSystem()->SetFocusedControl(control);
        return false;
    }
    if (current == m_slotBelow)
    {
        Scroll(1);
        unsigned int ref = m_slots.GetRefNr(m_slots.Count() - 1);
        ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        while (control->m_state == ControlState::Disabled)
            control = control->GetNextFocus(FOCUS_UP);
        GetSystem()->SetFocusedControl(control);
        return false;
    }
    if (m_slots.Find(current))
    {
        m_firstSlot = current;
        ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(current));
        SlotForControl(control->GetControlId());
    }
    else if (m_controls.Find(current))
        m_firstControl = current;
    CMenuWindow::OnFocusChanged(previous, current);
    return false;
}

// Local in saveloadmenups2.cpp. On Windows VC6 emits a static callback
// after ReadHeaders, but the original places it before HasSaveSpace.
int __cdecl CompareTime64(const void* first, const void* second)
{
    __int64 difference = static_cast<const CHeader::HeaderData*>(first)->timestamp
        - static_cast<const CHeader::HeaderData*>(second)->timestamp;
    if (difference > 0)
        return -1;
    if (difference < 0)
        return 1;
    return 0;
}

int CSaveLoadMenu::HasSaveSpace()
{
    if (!g_pSysFile->Exists(g_pSysInterface->SaveGamePath(), false))
        g_pSysFile->MakeDir(g_pSysInterface->SaveGamePath());
    unsigned __int64 size = static_cast<ZSysFileWin*>(g_pSysFile)->GetFreeDiskSpace(g_pSysInterface->SaveGamePath());
    if (size > 500 * 1024)
        return 1;
    return 0;
}

void CSaveLoadMenu::ReadHeaders()
{
    if (m_headers)
        delete[] m_headers;
    m_headers = 0;
    m_count = 0;
    CSaveInv inventory;
    REFTAB32 slots;
    inventory.GetHeaders(&slots);
    int index = 0;
    m_nextSlot = 0;
    RefRun it;
    REH2_FOR_EACH_REF(&slots, it, slot)
    {
        CHeader::HeaderData header = inventory.GetHeader(slot);
        if (!header.slot)
            slots.RunDelRef(&it);
        else
            header.CheckSlotGap(index, m_nextSlot);
    }
    if (!m_nextSlot)
        m_nextSlot = index + 1;
    m_count = slots.Count();
    m_headers = new CHeader::HeaderData[m_count];
    index = 0;
    RefRun next;
    REH2_FOR_EACH_REF(&slots, next, ref)
        m_headers[index++] = inventory.GetHeader(ref);
    qsort(m_headers, m_count, sizeof(CHeader::HeaderData), CompareTime64);
}

void CSaveLoadMenu::SetLabel(ZGROUP* group, const char* text)
{
    for (ZBaseGeom* geom = group->m_first; geom; geom = geom->Next)
        if (geom->IsDerivedFrom(ZCHAROBJ::TypeID))
            static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->SetText(text);
}

// ReadHeaders sorts the headers. Only the save menu adds a leading New row.
#pragma optimize("y", off)
void CSaveLoadMenu::ShowPage(int page)
{
    int row = 0;
    REFTAB* slots = &m_slots;
    if (slots)
    {
        RefRun it;
        slots->RunInitNxtRef(&it);
        for (REF ref = slots->RunNxtRef(&it); it._RunPtr; ref = slots->RunNxtRef(&it))
        {
            int index = FirstSlotOffset() + row + page;
            ZCONTROL* control = static_cast<ZCONTROL*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (index < m_count)
            {
                control->Enable();
                char text[256];
                if (index < 0)
                {
                    g_pSysInterface->BeforeFormat()->SPrintF(text, "%s",
                        g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface", "New"));
                    m_slotNumbers[row] = m_nextSlot;
                }
                else
                {
                    m_slotNumbers[row] = m_headers[index].slot;
                    // FileTimeToSysTime receives the two halves by value.
                    // Preserve the extra stack record and both restores.
                    // ESI holds this. The in-method restore label is relocated.
                    __int64 stamp = m_headers[index].timestamp;
                    SSystemTime local;
                    enum { countOffset = offsetof(CSaveLoadMenu, m_count) };
                    __asm
                    {
                        lea eax, restoreStack
                        push ebp
                        mov g_saveMenuStack, esp
                        push eax
                        push 2630e0c4h
                        push 127688h
                        lea ecx, local
                        push ecx
                        lea ecx, stamp
                        mov eax, [ecx+4]
                        push eax
                        mov eax, [ecx]
                        push eax
                        mov ecx, g_pSysFile
                        mov eax, [ecx]
                        call dword ptr [eax+2ch]
                        mov esp, g_saveMenuStack
                        pop ebp
                        mov edx, row
                        mov ecx, [esi+countOffset]
                        // The unpacked image has two NOPs between these
                        // paired loads and stores (0x557181 and 0x557182).
                        nop
                        nop
                        mov row, edx
                        mov [esi+countOffset], ecx
                    }
                restoreStack:
                    __asm
                    {
                        mov esp, g_saveMenuStack
                        pop ebp
                        mov dword ptr [esp-0ch], 0
                    }

                    const char* scene;
                    if (m_headers[index].flag)
                        scene = CLevelControl::GetNextLevelName(m_headers[index].lastCompletedScene)->scene;
                    else
                        scene = m_headers[index].scene;
                    g_pSysInterface->BeforeFormat()->SPrintF(text, "%s\t%d/%d %02d:%02d",
                        g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Titles", scene),
                        local.wMonth, local.wDay, local.wHour, local.wMinute);
                }

                for (ZBaseGeom* geom = control->m_first; geom; geom = geom->Next)
                    if (geom->IsDerivedFrom(ZCHAROBJ::TypeID))
                        static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->m_tabWidth =
                            (int)(GetSystem()->m_widthScale * 398.0f);
                SetLabel(control, text);
                control->Hide(false);
            }
            else
            {
                control->Disable();
                SetLabel(control, "");
                m_slotNumbers[row] = 0;
            }
            ++row;
        }
    }
    g_pSysInterface->m_engine->GeomRefToPtr(m_scrollUp)->Hide(page == 0);
    g_pSysInterface->m_engine->GeomRefToPtr(m_scrollDown)->Hide(
        FirstSlotOffset() + (page + m_slots.Count()) >= m_count);
}
#pragma optimize("", on)

void CSaveLoadMenu::ShowDialog(const char* name, bool error)
{
    ZWINDOW* window = static_cast<ZWINDOW*>(g_pSysInterface->m_engine->GeomRefToPtr(m_errorDialog));
    ZCHAROBJ* text = static_cast<ZCHAROBJ*>(window->FindGeom("ErrorText", 0));
    text->SetTextId("", name);
    ZGEOM* title = window->FindGeom("HeadLine", 0);
    if (title)
        title->Hide(!error);
    float pos[3];
    text->m_pBaseGeom->GetPos(pos);
    pos[1] = 60.0f;
    if (!error)
        pos[1] = 20.0f;
    text->SetPos(pos);
    GetSystem()->PushWindow(m_errorDialog);
}

void CSaveLoadMenu::ShowWaitDialog(const char* name)
{
    ZWINDOW* window = static_cast<ZWINDOW*>(g_pSysInterface->m_engine->GeomRefToPtr(m_waitDialog));
    ZCHAROBJ* title = static_cast<ZCHAROBJ*>(window->FindGeom("HeadLine", 0));
    if (title)
        title->SetTextId("", name);
    GetSystem()->PushWindow(m_waitDialog);
}

void CSaveLoadMenu::Save()
{
    unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "LevelControlCode");
    CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
    int oldSaves = level->RemainingSaves();
    ShowWaitDialog("AllLevels/Interface/PleaseWait");
    g_pSysInterface->m_currentRender->Update();
    GetSystem()->PopWindow();
    WindowCount(GetSystem());
    if (!g_pSysInterface->m_engine->SaveGame(m_saveSlot))
    {
        CSaveInv inv;
        int difficulty = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "lethed");
        if (inv.Save(m_saveSlot, difficulty, false, false))
            return;
    }
    level->SetRemainingSaves(oldSaves);
    ShowDialog("AllLevels/Interface/DiskError", true);
}

bool CSaveLoadMenu::RequestSave(unsigned int slot, bool)
{
    unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "LevelControlCode");
    CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
    const char* reason = level->MayNotSave();
    if (reason)
    {
        ShowDialog(reason, true);
        return false;
    }
    // The Windows caller tests only the low byte of the integer result.
    if (!static_cast<unsigned char>(HasSaveSpace()))
    {
        ShowDialog("AllLevels/Interface/DiskFull", true);
        return false;
    }
    m_saveSlot = slot;
    g_pSysInterface->m_engine->SetSaveObject(this);
    return false;
}

bool CSaveLoadMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case 0:
        GetSystem()->PopWindow();
        break;
    case CConfirmationDialog::Cancel:
        CloseConfirmation();
        break;
    case CConfirmationDialog::Confirm:
        {
            unsigned int selected = m_pendingCommand;
            CloseConfirmation();
            OnCommand(selected);
        }
        break;
    case ScrollUpCommand:
        Scroll(-1);
        break;
    case ScrollDownCommand:
        Scroll(1);
        break;
    }
    return false;
}

unsigned int CSaveLoadMenu::SlotForControl(int id)
{
    return m_slotNumbers[id - FirstSlotCommand];
}

void CSaveLoadMenu::ShowConfirmation(unsigned int command)
{
    if (m_confirmationDialog)
    {
        ShowMenuConfirmation(this, m_confirmationDialog, command, m_pendingCommand);
    }
    else
        OnCommand(command);
}

void CSaveLoadMenu::CloseConfirmation()
{
    HideMenuConfirmation(this, m_pendingCommand);
    m_blockCommands = false;
}

bool CSaveMenu::OnCommand(unsigned int command)
{
    unsigned int first = m_page ? FirstSlotCommand : FirstSlotCommand + 1;
    if (command >= first && command < 100)
    {
        if (m_blockCommands)
            return true;
        CConfirmationDialog::m_sMessage = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Interface", "ConfirmationOverwrite");
        ShowConfirmation(command + 200);
    }
    else if (command == FirstSlotCommand || (command >= 201 && command < 300))
    {
        if (m_blockCommands)
            return true;
        if (command == FirstSlotCommand)
        {
            if (m_count >= 100)
            {
                ShowDialog("AllLevels/Interface/SaveGameMaxReached", false);
                return false;
            }
        }
        else if (command > 200)
            command -= 200;
        unsigned int slot = SlotForControl(command);
        m_geom->SendCommand(
            static_cast<unsigned int>(CComRead(g_pSysInterface->m_engine->GetSceneCom(), "rINGAMEMENU")),
            REH2_REGISTER_MESSAGE("MSG_SHOWINGAMEMENU", 880), 0);
        g_bLoadingOrSaving = true;
        RequestSave(slot, command == 2);
    }
    else
        return CSaveLoadMenu::OnCommand(command);
    return false;
}

bool CSaveMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    return CSaveLoadMenu::OnWindowOpen(sender, opening);
}

bool CSaveMenu::OnWindowClose(unsigned int sender, bool closing)
{
    return CSaveLoadMenu::OnWindowClose(sender, closing);
}

void CLoadMenu::ReadInput(DBREAD& input)
{
    CSaveLoadMenu::ReadInput(input);
    m_fadeGroup = input;
    SetFadeOutGroup(m_fadeGroup);
}

bool CLoadMenu::OnCommand(unsigned int command)
{
    if (command < 1 || command >= 100)
        return CSaveLoadMenu::OnCommand(command);
    if (m_blockCommands)
        return true;
    int slot = SlotForControl(command);
    CSaveInv inv;
    CHeader::HeaderData header;
    header = inv.GetHeader(slot);
    inv.Clear();
    g_bLoadingOrSaving = true;
    if (inv.Load(slot))
    {
        g_pSysInterface->m_engine->GetGlobalCom()->SetVal(
            "strHighestCompletedScene", header.highestCompletedScene, CCOM_TYPE_STRING);
        g_pSysInterface->m_engine->GetGlobalCom()->SetVal(
            "strLastCompletedScene", header.lastCompletedScene, CCOM_TYPE_STRING);
        g_pSysInterface->m_engine->GetGlobalCom()->SetVal("lethed", header.difficulty);
        if (header.flag)
        {
            g_pSysInterface->m_engine->GetGlobalCom()->SetVal("lRestoreSaveInv", slot, CCOM_TYPE_INT32);
            g_pSysInterface->m_engine->PopScene();
            const char* name = CLevelControl::GetNextLevel(header.scene)->briefing;
            MYSTR scene = name;
            g_pSysInterface->m_engine->PushScene(scene);
        }
        else
        {
            GetSystem()->PopWindow();
            GetSystem()->PopWindow();
            m_geom->Hide(true);
            ShowWaitDialog("AllLevels/Interface/PleaseWait");
            GetSystem()->SetShowMouse(false);
            g_pSysInterface->m_currentRender->Update();
            g_pSysInterface->m_engine->LoadGame(slot);
        }
        return false;
    }
    GetSystem()->PopWindow();
    ShowDialog("AllLevels/Interface/LoadFailed", false);
    return false;
}

void CLoadMenu::FocusSlots()
{
    CSaveLoadMenu::FocusSlots();
    if (m_count <= 0)
    {
        GetSystem()->PopWindow();
        ShowDialog("AllLevels/Interface/NoSaveFiles", false);
    }
    else
    {
        GetSystem()->SetFocusedControl(0);
        GetSystem()->SetFocusedControl(m_geom->GetDefaultFocus());
        ShowSelectButton(static_cast<ZCONTROL*>(m_geom->GetDefaultFocus()), true);
    }
}

bool CDeleteMenu::OnCommand(unsigned int command)
{
    if (command >= FirstSlotCommand && command <= m_slots.Count() + FirstSlotCommand)
    {
        if (m_blockCommands)
            return true;
        m_oldFocus = static_cast<ZCONTROL*>(GetSystem()->GetFocusedControl());
        // The returned string is converted and discarded.
        static_cast<char*>(m_oldFocus->CalcTotalNameShort(true));
        unsigned int slot = SlotForControl(command);
        CConfirmationDialog::m_sMessage = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Interface", "ConfirmationDelete");
        ShowConfirmation(slot + 0x1000);
        return false;
    }
    if (command >= 0x1001 && command < 0x2000)
    {
        if (m_blockCommands)
            return true;
        command -= 0x1000;
        bool deleted = g_pSysInterface->m_engine->DeleteSaveGame(command);
        MYSTR path = CSaveInv::GetFileName(command);
        if (deleted)
        {
            g_pSysFile->Delete(path);
            if (!g_pSysFile->Exists(path, false))
                return false;
        }
        GetSystem()->PopWindow();
        ShowDialog("AllLevels/Interface/DeleteFailed", false);
        return false;
    }
    return CSaveLoadMenu::OnCommand(command);
}

bool CDeleteMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    if (opening)
        m_oldFocus = 0;
    return CSaveLoadMenu::OnWindowOpen(sender, opening);
}

bool CDeleteMenu::OnWindowClose(unsigned int sender, bool closing)
{
    if (!closing)
        m_oldPage = m_page;
    return CSaveLoadMenu::OnWindowClose(sender, closing);
}

void CDeleteMenu::FocusSlots()
{
    m_focusSlots = true;
    m_firstSlot = m_slots.GetRefNr(0);
    m_firstControl = m_controls.GetRefNr(0);
    ReadHeaders();
    if (m_count <= 0)
    {
        GetSystem()->PopWindow();
        ShowDialog("AllLevels/Interface/NoSaveFiles", false);
        return;
    }
    m_page = m_oldPage;
    UpdatePage();
    if (m_oldFocus)
        GetSystem()->SetFocusedControl(m_oldFocus);
    else
        GetSystem()->SetFocusedControl(m_geom->GetDefaultFocus());
    ZWINGROUP* focus = GetSystem()->GetFocusedControl();
    if (focus && focus->IsDerivedFrom(0x80100032))
    {
        ZCONTROL* control = static_cast<ZCONTROL*>(focus);
        int slot = control->GetControlId() + m_page - FirstSlotCommand;
        if (slot >= m_count)
            GetSystem()->SetFocusedControl(control->GetNextFocus(FOCUS_UP));
    }
    ZCONTROL* selected = static_cast<ZCONTROL*>(GetSystem()->GetFocusedControl());
    ShowSelectButton(selected, true);
    m_blockCommands = false;
}

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_SaveErrorDialog_ClassInfo(
    "ZWINDOW_SaveErrorDialog", sizeof(CSaveErrorDialog), 0, "SaveErrorDialog", "ZWINDOW",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSaveErrorDialog>::AllocOne);

inline void CSaveErrorDialog::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    m_geom->Hide(true);
    m_setVisible = (int)input != 0;
    m_center = (int)input != 0;
    ScaleSubpositionsToAspect();
}

inline void CSaveErrorDialog::Load2()
{
    DBREAD& input = *GetInput();
    m_setVisible = (int)input != 0;
    m_center = (int)input != 0;
}

inline bool CSaveErrorDialog::OnWindowOpen(unsigned int sender, bool opening)
{
    CMenuWindow::OnWindowOpen(sender, opening);
    m_wasPaused = g_pSysInterface->m_engine->IsPaused();
    g_pSysInterface->m_engine->PauseScene(true);
    ZCAMERA* camera = GetSystem()->GetCamera();
    m_cameraActive = (camera->m_flags & ZCAMERA::Active) != 0;
    camera->ActivateCam();
    m_mouseVisible = GetSystem()->m_mouseVisible;
    GetSystem()->SetShowMouse(true);
    unsigned int cui = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "CUI");
    m_geom->SendCommand(cui, REH2_REGISTER_MESSAGE("DisableCUI", 1226), 0);
    if (m_center)
    {
        float center[3], position[3];
        m_geom->CalcRealCenSize(center, position);
        position[0] = float_floor((g_pSysInterface->m_displayWidth >> 1) - center[0]);
        position[1] = float_floor((g_pSysInterface->m_displayHeight >> 1) - center[1]);
        position[2] = 0.0f;
        m_geom->SetPos(position);
        m_geom->Hide(false);
    }
    if (m_setVisible)
        SetVisibility(1.0f, (ZGROUP*)0);
    return false;
}

inline bool CSaveErrorDialog::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    if (!m_wasPaused)
        g_pSysInterface->m_engine->PauseScene(false);
    if (!m_cameraActive)
        GetSystem()->GetCamera()->DeactivateCam();
    GetSystem()->SetShowMouse(m_mouseVisible);
    unsigned int cui = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "CUI");
    m_geom->SendCommand(cui, REH2_REGISTER_MESSAGE("EnableCUI", 1249), 0);
    return false;
}

inline bool CSaveErrorDialog::OnCommand(unsigned int command)
{
    return ErrorDialogCommand(this, command);
}
