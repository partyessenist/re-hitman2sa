#ifndef REH2_GEOMORIGIN_H
#define REH2_GEOMORIGIN_H

#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

// GetRootPoint transforms its argument in place. Start at the local
// origin for both the ZGEOM virtual and the ZBaseGeom implementation.
// Preserve a member pointer load after the clear, including the two wheels.
template<class T>
static inline void OriginInRoot(float* origin, T* const& geom)
{
    vset(origin, 0.0f, 0.0f, 0.0f);
    geom->GetRootPoint(origin);
}

template<class T, class U>
static inline void OriginInLocal(float* position, T* const& geom, U* const& owner)
{
    OriginInRoot(position, geom);
    owner->GetLocalPoint(position);
}

#endif
