#ifndef REH2_PACKEDANIM_INLINE_H
#define REH2_PACKEDANIM_INLINE_H

#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/zanimfile.h"

// Movement records and script handles use a byte offset from the ANM
// root. Their callers decide what zero and negative values mean.
static inline AnimHeader* PackedAnim(int handle)
{
    return reinterpret_cast<AnimHeader*>(
        reinterpret_cast<char*>(g_pSysInterface->m_engine->m_pPackedAnims) + handle);
}

static inline int PackedAnimOffset(const AnimHeader* anim)
{
    return reinterpret_cast<const char*>(anim)
        - reinterpret_cast<const char*>(g_pSysInterface->m_engine->m_pPackedAnims);
}

#endif
