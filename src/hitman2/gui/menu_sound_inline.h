#ifndef REH2_MENU_SOUND_INLINE_H
#define REH2_MENU_SOUND_INLINE_H

#include "engine/system/sysinterface.h"
#include "engine/timetype_math.inl"

// Keep timestamp assignment with each caller. The map updates it after
// deleting the previous sound. The sound menu updates it before deletion.
inline bool MenuSoundReady(const TIMETYPE& time, const bool& enabled = true)
{
    const int delayTicks = 10;
    return g_pSysInterface->m_sound && enabled &&
           (g_pSysInterface->m_actTime - time).secs > delayTicks;
}

#endif
