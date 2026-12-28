#include "engine/zwindows/zbutton.h"
#include "engine/zwindows/controlstate.h"
#include "engine/zwindows/winsys.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zwindows/osdsound_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/dblk.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

__declspec(dllexport) ZGEOMCLASSINFO ZBUTTON_ClassInfo("ZBUTTON", sizeof(ZBUTTON), "ZCONTROL", ZBUTTON::TypeID, 0, 0,
    ZGEOMAllocator<ZBUTTON>::AllocOne);

ZBUTTON::ZBUTTON(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCONTROL(info, name, base)
{
    m_buttonType = BUTTON_NORMAL;
    m_clickSound = 0;
    m_focusSound = 0;
    m_unknown_00a8 = 1;
}

void ZBUTTON::CopyDataBlock(DBLK* block)
{
    ZCONTROL::CopyDataBlock(block);
    int checked;
    block->Get(&checked, 1);
    block->Get(&m_buttonType, 1);
    block->Get(&m_focusSound, 1);
    block->Get(&m_clickSound, 1);
    block->NextBlock();
    switch (checked)
    {
    case 0:
        m_state = ControlState::Normal;
        break;
    case 1:
        m_state = ControlState::Checked;
        break;
    default:
        m_state = ControlState::Normal;
        break;
    }
}

void ZBUTTON::CopyData(const ZGEOM* source)
{
    ZCONTROL::CopyData(source);
    const ZBUTTON* button = static_cast<const ZBUTTON*>(source);
    m_buttonType = button->m_buttonType;
    m_unknown_00a8 = button->m_unknown_00a8;
    m_clickSound = button->m_clickSound;
    m_focusSound = button->m_focusSound;
}

void ZBUTTON::ClassInit()
{
    if (g_pSysInterface->m_sound && (!m_focusSound || !m_clickSound))
    {
        int set = FindOSDSoundSet();
        if (!m_focusSound)
            m_focusSound = FindSoundSetMember(set, "OSD_Cursor");
        if (!m_clickSound)
            m_clickSound = FindSoundSetMember(set, "OSD_Enter");
    }
    ZCONTROL::ClassInit();
}

inline void ZBUTTON::CheckButton(bool checked)
{
    if (checked)
        SetState(ControlState::Checked);
    else
        SetState(ControlState::Normal);
}

inline bool ZBUTTON::IsChecked()
{
    return (m_state & ControlState::Checked) ? true : false;
}

void ZBUTTON::Push(bool)
{
    if (m_state == ControlState::Disabled)
        return;
    if (m_buttonType != BUTTON_CHECK)
        SetState(ControlState::Pushed);
    GetSystem()->SetFocusedControl(this);
    GetSystem()->AddSubscriber(ZWM_KEY_UP, unsigned(VK_LBUTTON), this, 10.0f, true);
}

bool ZBUTTON::OnKeyUp(unsigned int key)
{
    if (key == VK_LBUTTON && m_state == ControlState::Pushed)
    {
        SetState(ControlState::Normal);
        return true;
    }
    return ZCONTROL::OnKeyUp(key);
}

void ZBUTTON::Release()
{
    if (m_state != ControlState::Disabled && m_buttonType != BUTTON_CHECK)
        SetState(ControlState::Normal);
}

bool ZBUTTON::OnMouseMove(float* point)
{
    if (m_state == ControlState::Disabled)
        return true;
    return ZCONTROL::OnMouseMove(point);
}

static inline bool CanHandleMouseTransition(const ZBUTTON* button)
{
    return button->m_buttonType != BUTTON_CHECK &&
        button->m_state != ControlState::Disabled && button->m_state != ControlState::Pushed;
}

void ZBUTTON::MouseLeave()
{
    if (CanHandleMouseTransition(this))
        ZCONTROL::MouseLeave();
}

void ZBUTTON::MouseEnter(bool pressed)
{
    if (CanHandleMouseTransition(this))
    {
        if (pressed)
            PlaySound(m_clickSound);
        else
            PlaySound(m_focusSound);
        ZCONTROL::MouseEnter(pressed);
    }
}

void ZBUTTON::Click()
{
    if (m_state != ControlState::Disabled)
    {
        if (m_buttonType == BUTTON_CHECK)
        {
            if (IsChecked())
                CheckButton(false);
            else
                CheckButton(true);
        }
        ZCONTROL::Click();
    }
}

void ZBUTTON::SetButtonType(_ButtonTypes type)
{
    m_buttonType = type;
}

void ZBUTTON::PlaySound(SREF wave)
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
}
