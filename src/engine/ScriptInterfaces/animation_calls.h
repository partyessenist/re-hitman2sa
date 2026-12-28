#ifndef REH2_ANIMATION_CALLS_H
#define REH2_ANIMATION_CALLS_H

#include "engine/enginedata/packedanim_inline.h"
#include "engine/geomsextend/zlnkobj.h"

static inline int ScriptAnimMode(unsigned int flags)
{
    int mode = ZBoneAnim::StartNow;
    if (flags & 1)
        mode = ZBoneAnim::StartNow | ZBoneAnim::Loop;
    if (flags & 2)
        mode |= ZBoneAnim::Priority;
    return mode;
}

#endif
