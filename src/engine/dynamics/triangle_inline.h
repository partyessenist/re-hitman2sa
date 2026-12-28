#ifndef REH2_DYNAMICS_TRIANGLE_INLINE_H
#define REH2_DYNAMICS_TRIANGLE_INLINE_H

#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/fastboxcoli.h"

// Both dynamics tests reject the endpoints. Windows keeps the particle
// numerator on the x87 stack and uses a reciprocal for rigid bodies.
enum TriangleDivision { DirectDivision, MultiplyReciprocal };

template<TriangleDivision division>
static inline bool IntersectDynamicsTriangle(float* hit, const float* start, const float* direction,
    const float* vertex, const float* matrix, float& time, bool twoSided)
{
    float dot = direction[0] * matrix[2] + direction[1] * matrix[5] + direction[2] * matrix[8];
    if (!twoSided && dot > 0.0f)
        return false;
    if (fast_fabs(dot) < 0.000001f)
        return false;
    V3 local;
    vsub(local, start, vertex);
    if (division == MultiplyReciprocal)
        time = (local[0] * matrix[2] + local[1] * matrix[5] + local[2] * matrix[8]) * (-1.0f / dot);
    else
        time = -(local[0] * matrix[2] + local[1] * matrix[5] + local[2] * matrix[8]) / dot;
    if (time <= 0.0f || time >= 1.0f)
        return false;
    vaddscalar(local, direction, time);
    if (!InsideTriangle(local, matrix))
        return false;
    vadd(hit, local, vertex);
    return true;
}

#endif
