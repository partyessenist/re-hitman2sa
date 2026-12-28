#ifndef REH2_EXTPOLYMATH_INLINE_H
#define REH2_EXTPOLYMATH_INLINE_H

#include "extpolymath.h"
#include "zmath_inline.h"

// FDR 1752, type 1250. All three Windows callers use the same winding.
// CalcNormal has a separate fallback for short normals.
inline void COLI::Normal(float* normal) const
{
    float edgeAB[3], edgeAC[3];
    vsub(edgeAB, vP2, vP1);
    vsub(edgeAC, vP3, vP1);
    vcross(normal, edgeAC, edgeAB);
    vnorm(normal);
}

#endif
