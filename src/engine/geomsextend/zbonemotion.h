#ifndef REH2_ZBONEMOTION_H
#define REH2_ZBONEMOTION_H

#include "zlnkobj.h"

struct ZBoneMotionState
{
    // Provisional names for the per-bone state, independent of the link.
    enum Flag
    {
        Playing = 1,
        BlendDestination = 2,
        MotionMask = Playing | BlendDestination,
        Display = 8
    };

    bool InMotion() const { return (flags & MotionMask) != 0; }

    // Signed-byte scale of the stored default pose, independent of ANM keys.
    enum { RotationScale = 112 };

    void GetRotation(Q4& rotation) const
    {
        rotation[0] = pose[0] * (1.0f / RotationScale);
        rotation[1] = pose[1] * (1.0f / RotationScale);
        rotation[2] = pose[2] * (1.0f / RotationScale);
        rotation[3] = pose[3] * (1.0f / RotationScale);
    }

    void SetRotation(const Q4& rotation)
    {
        pose[0] = (signed char)(rotation[0] * RotationScale);
        pose[1] = (signed char)(rotation[1] * RotationScale);
        pose[2] = (signed char)(rotation[2] * RotationScale);
        pose[3] = (signed char)(rotation[3] * RotationScale);
    }

    float time;
    unsigned int flags;
    // Record zero stores half the root translation. Others store quaternions.
    signed char pose[4];
    const ZDeltaBone* delta;
    BONEANIM anim;
    ZBoneAnim* link;
};

inline const ZBoneMotionState* ZLNKOBJ::GetBoneMotion(int index) const
{
    return &m_motion[index];
}

#endif
