#ifndef REH2_ZLNKOBJ_INLINE_H
#define REH2_ZLNKOBJ_INLINE_H

#include "zlnkobj.h"
#include "engine/zstdlib/zmath.h"
#include "engine/drawing/zbonemodifybase.h"

inline const ZBone* ZLNKOBJ::GetBones() const
{
    return m_boneModifier->GetBones(this);
}

// Only the actor subtracts the first frame before the remainder.
static inline float BoneAnimPhase(const ZBoneAnim* link, const float& frame, const float& first = 0.0f)
{
    return FloatRemainder(frame - first, link->m_frames) / link->m_frames;
}

static inline int BoneAnimCycle(const ZBoneAnim* link, float frame)
{
    return static_cast<int>(frame * link->m_inverseFrames);
}

// Reload the geometry after the virtual focus query when it is a member.
static inline void FocusInRoot(float* position, float* matrix, ZGEOM* const& geom)
{
    static_cast<ZLNKOBJ*>(geom)->GetFocusMatPos(matrix, position);
    geom->GetRootPoint(position);
}

#endif
