#ifndef REH2_SOUNDSET_INLINE_H
#define REH2_SOUNDSET_INLINE_H

#include "audio.h"
#include "engine/system/sysinterface.h"

// Callers supply their own checks for the sound interface and the set.
// A match can identify either a sound or another set. Keep both signed
// and unsigned fields by reference until the virtual call for VC6.
template<class T>
inline int FindSoundSetMember(const T& set, const char* name)
{
    return g_pSysInterface->m_sound->FindInSoundSet(set, name);
}

#endif
