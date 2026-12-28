#ifndef REH2_ITEMVELOCITY_H
#define REH2_ITEMVELOCITY_H

#include "engine/zstdlib/zmath_types.h"

// SLUS retains SRigidBodyVelocity in CRigidBody::SetVelocity. Member names
// are provisional. All four callers write the interval after the two poses.
struct SRigidBodyVelocity
{
    M33 matrix, nextMatrix;
    V3 position, nextPosition;
    V1 interval;
};

#endif
