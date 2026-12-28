#ifndef REH2_ZCUBEGRID_INLINE_H
#define REH2_ZCUBEGRID_INLINE_H

#include "engine/zstdlib/zmath_inline.h"

// Grid cells and particle boxes use the same winding on both Z faces.
// Passing the extents by reference preserves the VC6 particle loads.
static inline void BoxCorners(V3* corners, const float& x, const float& y, const float& z)
{
    vset(corners[0],  x,  y,  z);
    vset(corners[1],  x, -y,  z);
    vset(corners[2], -x, -y,  z);
    vset(corners[3], -x,  y,  z);
    vset(corners[4],  x,  y, -z);
    vset(corners[5],  x, -y, -z);
    vset(corners[6], -x, -y, -z);
    vset(corners[7], -x,  y, -z);
}

#endif
