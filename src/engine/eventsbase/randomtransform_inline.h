#ifndef REH2_RANDOMTRANSFORM_INLINE_H
#define REH2_RANDOMTRANSFORM_INLINE_H

#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zmath.h"

// Provisional helper names. The emitter applies its offset before the
// random rotation. The speed request and spawn event rotate first.
static inline void RandomSpread(float* v, const float* spread)
{
    vrand(v);
    vmul(v, spread);
}

static inline void RandomizeRotation(float* matrix, const float* spread, float* angles)
{
    RandomSpread(angles, spread);
    mrot(matrix, angles);
}

static inline void RandomizePosition(float* position, const float* matrix, const float* spread, float* offset)
{
    RandomSpread(offset, spread);
    vmmul(offset, matrix);
    vadd(position, offset);
}

#endif
