#ifndef REH2_ZRUNMATPOSANIM_INLINE_H
#define REH2_ZRUNMATPOSANIM_INLINE_H

#include "zmath.h"
#include "zmath_inline.h"

// Preserve the second geometry lookup after GetRootTM. Doors use
// ZBaseGeom directly, other animation users call through ZGEOM.
template<class T>
static inline void GetAnimLocalMatPos(T* const& geom, float* matrix, float* position)
{
    geom->GetRootTM(matrix, position);
    geom->Parent()->GetLocalMatPos(matrix, position);
}

// Doors store the sample relative to the geometry. The matrix event
// and spline instead store the geometry relative to the sample.
// Keep both position pointers by reference so VC6 forms their
// addresses at the same point as the direct vector operations.
static inline void CalcAnimOffset(float* mat, float* const& pos,
                                         const float* referenceMat, const float* const& referencePos)
{
    vsub(pos, referencePos);
    mmtmul(mat, referenceMat);
}

static inline void ApplyAnimRotation(float* result, const float* mat, const float* offsetMat)
{
    mcpy(result, offsetMat);
    mmmul(result, mat);
}

#endif
