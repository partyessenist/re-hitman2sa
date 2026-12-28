#ifndef REH2_BOUNDS_INLINE_H
#define REH2_BOUNDS_INLINE_H

#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

// Inferred helpers shared by several CalcCenSize implementations.
enum { BoundsRadiusPadding = 1 };

static inline float BoundsRadius(const float* size)
{
    return vlen(size) + BoundsRadiusPadding;
}

// Windows inlines this component clamp before ZGATE calls SetSize.
// A separate function changes the addressing of the three stores in
// SetSizeSimple. The argument must be a simple array lvalue.
#define REH2_CLAMP_EXTENTS(SIZE) \
    do { \
        const float minimum = 1.0f / 8192.0f; \
        if ((SIZE)[0] < minimum) (SIZE)[0] = minimum; \
        if ((SIZE)[1] < minimum) (SIZE)[1] = minimum; \
        if ((SIZE)[2] < minimum) (SIZE)[2] = minimum; \
    } while (0)

// Compute the low endpoint first. Only pass expressions without side
// effects. VC6 changes the two ZViewNotifyCheckBox paths for a function.
#define REH2_BOUNDS_FROM_CENTER(low, high, center, extent) \
    do { \
        vsub((low), (center), (extent)); \
        vadd((high), (center), (extent)); \
    } while (0)

static inline void HalfExtents(float* size, const float* high, const float* low)
{
    vsub(size, high, low);
    vscalar(size, 0.5f);
}

// Drawn strip and bone boxes both derive the center from the upper
// corner after rounding the half extent.
static inline void BoundsFromMaximum(float* center, float* size, const float* high, const float* low)
{
    HalfExtents(size, high, low);
    vsub(center, high, size);
}

// Average the endpoints in caller order before computing size.
static inline void BoundsMidpoint(float* center, const float* first, const float* second)
{
    vadd(center, first, second);
    vscalar(center, 0.5f);
}

// Preserve the ordered comparisons. A function changes x87 scheduling
// in CheckBoxInsidePrim or both callers of UniformExtents.
#define REH2_LARGEST_EXTENT(extent, size) \
    do { \
        (extent) = (size)[0]; \
        if ((extent) < (size)[1]) (extent) = (size)[1]; \
        if ((extent) < (size)[2]) (extent) = (size)[2]; \
    } while (0)

static inline void UniformExtents(float* out, const float* size)
{
    float extent;
    REH2_LARGEST_EXTENT(extent, size);
    vset(out, extent, extent, extent);
}

#endif
