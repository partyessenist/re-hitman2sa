#ifndef REH2_ZPLAYER_INLINE_H
#define REH2_ZPLAYER_INLINE_H

#include "zplayer.h"

// Provisional name shared by the three actor sound handlers.
static inline bool SuppressesFootsteps(ZGEOM* source)
{
    return source && source->IsDerivedFrom(ZPlayer::TypeID) &&
        (static_cast<ZPlayer*>(source)->m_flags & MoveIdle);
}

#endif
