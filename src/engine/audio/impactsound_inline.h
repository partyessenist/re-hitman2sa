#ifndef REH2_IMPACTSOUND_INLINE_H
#define REH2_IMPACTSOUND_INLINE_H

#include "engine/audio/audio.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/system/sysinterface.h"

// Provisional helper names. The rigid-body caller keeps a zero
// surface if there is no texture, before this descriptor test.
inline int ImpactMaterial(const ZMaterialDesc* material)
{
    return material ? material->m_groundMaterial : g_pSysInterface->m_sound->FindMaterial("default");
}

#define REH2_SET_IMPACT_PITCH(sound, range, line) \
    (sound)->SetPitch(static_cast<int>((g_pSysInterface->FRand(REH2_SOURCE_FILE, line) - 0.5f) * (range)))

#endif
