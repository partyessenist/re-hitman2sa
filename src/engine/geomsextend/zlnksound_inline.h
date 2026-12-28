#ifndef REH2_ZLNKSOUND_INLINE_H
#define REH2_ZLNKSOUND_INLINE_H

#include "zlnkwhands.h"
#include "engine/ref.h"
#include "engine/audio/soundset_inline.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zbasegeom.h"

// Shared playback at the linked object's local pose. The enclosing
// group supplies the parent transform for both actor and player sounds.
static inline SREF PlayLinkSound(const ZLNKWHANDS* owner, int set, const char* name)
{
    int wave = FindSoundSetMember(set, name);
    if (!wave)
        return 0;
    return static_cast<ZGROUP*>(owner->Parent())->AddSound3d(
        owner->m_pBaseGeom->Mat(), owner->m_pBaseGeom->Pos(), wave, 0, 0, 0);
}

#endif
