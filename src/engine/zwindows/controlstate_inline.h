#ifndef REH2_CONTROLSTATE_INLINE_H
#define REH2_CONTROLSTATE_INLINE_H

#include "engine/zwindows/controlstate.h"

static const unsigned int ControlFallbackColor = 0xffff9988;

template<class T>
static inline bool LookupControlColor(const T* owner, unsigned int state, unsigned int& color)
{
    switch (state)
    {
    case ControlState::Normal: color = owner->m_colors.normal; break;
    case ControlState::Pushed: color = owner->m_colors.pushed; break;
    case ControlState::Hover: color = owner->m_colors.hover; break;
    case ControlState::Focused: color = owner->m_colors.focused; break;
    case ControlState::Checked: color = owner->m_colors.checked; break;
    case ControlState::Disabled: color = owner->m_colors.disabled; break;
    default: return false;
    }
    return true;
}

#endif
