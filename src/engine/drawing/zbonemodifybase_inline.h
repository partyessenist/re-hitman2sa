#ifndef REH2_ZBONEMODIFYBASE_INLINE_H
#define REH2_ZBONEMODIFYBASE_INLINE_H

#include "engine/drawing/zbonemodifybase.h"
#include "engine/zstdlib/zmath_inline.h"

inline void ZBoneModifyBase::SetHeadTarget(float weight, const float* point)
{
    m_headWeight = weight;
    vcpy(m_headTarget, point);
}

inline void ZBoneModifyBase::SetAimTarget(float weight, const float* point, bool removing)
{
    m_aimWeight = weight;
    vcpy(m_aimTarget, point);
    m_removingAim = removing;
}

#endif
