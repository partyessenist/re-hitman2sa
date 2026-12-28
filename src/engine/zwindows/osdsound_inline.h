#ifndef REH2_OSDSOUND_INLINE_H
#define REH2_OSDSOUND_INLINE_H

#include "engine/audio/soundset_inline.h"

// Provisional names. The button and menus look up the first OSD set.
// CUI and InfoDisplay receive an explicit set index from the scene.
inline int FindOSDSoundSet()
{
    return g_pSysInterface->m_sound->FindSoundSet("OSD");
}

inline void InitOSDSounds(int& set, int& cursor, int& enter, int& leave)
{
    set = FindOSDSoundSet();
    cursor = FindSoundSetMember(set, "OSD_Cursor");
    enter = FindSoundSetMember(set, "OSD_Enter");
    leave = FindSoundSetMember(set, "OSD_Exit");
}

#endif
