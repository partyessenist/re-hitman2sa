#ifndef REH2_ZMATH_INLINE_H
#define REH2_ZMATH_INLINE_H

#include <math.h>

static inline float ASIN(float a)
{
    if (a > 1.0f)
        return 1.57079633f;
    if (a < -1.0f)
        return -1.57079633f;
    return (float)asin(a);
}

static inline float ACOS(float a)
{
    if (a > 1.0f)
        return 0.0f;
    if (a < -1.0f)
        return 3.14159265f;
    float angle = acos(a);
    return angle;
}

inline float __fastcall vdot(const float* v0, const float* v1)
{
    return v0[0] * v1[0] + v0[1] * v1[1] + v0[2] * v1[2];
}

inline float __fastcall vlen(const float* v0)
{
    return sqrt(v0[0] * v0[0] + v0[1] * v0[1] + v0[2] * v0[2]);
}

template<class D, class S>
inline void __fastcall vcpy(D* v0, const S* v1)
{
    v0[0] = v1[0];
    v0[1] = v1[1];
    v0[2] = v1[2];
}

inline float __fastcall vlen2(const float* v0)
{
    return v0[0] * v0[0] + v0[1] * v0[1] + v0[2] * v0[2];
}

static inline void vset(float* v, float x, float y, float z)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
}

// The unary vector clear is also outlined at 0x462ce0. Its name and
// those of the two exact component tests remain provisional.
inline void __fastcall vzero(float* v)
{
    v[0] = v[1] = v[2] = 0.0f;
}

static inline bool VectorIsZero(const float* value)
{
    return value[0] == 0.0f && value[1] == 0.0f && value[2] == 0.0f;
}

static inline bool SameVector(const float* a, const float* b)
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
}

static inline void identityMatrix(float* matrix)
{
    vset(matrix + 6, 1.0f, 0.0f, 0.0f);
    vset(matrix + 3, 0.0f, 1.0f, 0.0f);
    vset(matrix, 0.0f, 0.0f, 1.0f);
}

#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
// VC6 x86 helpers for three-component vectors. The compiler
// owns argument locations, register saves and the surrounding control flow.
// Finish reading the inputs before storing any component through the destination.

#include "zmath_x87.h"

inline void __fastcall vmmul(float* v0, const float* v1, const float* m0)
{
    __asm mov ecx, v0
    __asm mov edx, v1
    __asm mov ebx, m0
    REH2_TRANSFORM(edx, ebx, 24, 12, 0, 28, 16, 4, 32, 20, 8)
}

inline void vmtmul(float* v0, const float* v1, const float* m0)
{
    __asm mov ecx, v0
    __asm mov edx, v1
    __asm mov ebx, m0
    REH2_TRANSFORM(edx, ebx, 24, 28, 32, 12, 16, 20, 0, 4, 8)
}

#undef REH2_TRANSFORM

inline void vadd(float* vres, const float* v0, const float* v1)
{
    __asm
    {
        mov ecx, vres
        mov edx, v0
        mov ebx, v1
        fld dword ptr [edx]
        fadd dword ptr [ebx]
        fld dword ptr [edx+4]
        fadd dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fadd dword ptr [ebx+8]
        fxch st(2)
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+4]
        fstp dword ptr [ecx+8]
    }
}

inline void __fastcall vadd(float* v0, const float* v1)
{
    __asm
    {
        mov ecx, v0
        mov edx, v1
        fld dword ptr [ecx]
        fadd dword ptr [edx]
        fld dword ptr [ecx+4]
        fadd dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fadd dword ptr [edx+8]
        fxch st(2)
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+4]
        fstp dword ptr [ecx+8]
    }
}

inline void __fastcall vsub(float* v, const float* other)
{
    __asm
    {
        mov ecx, v
        mov edx, other
        fld dword ptr [ecx]
        fsub dword ptr [edx]
        fld dword ptr [ecx+4]
        fsub dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fsub dword ptr [edx+8]
        fxch st(2)
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+4]
        fstp dword ptr [ecx+8]
    }
}

inline void __fastcall vsub(float* vres, const float* v0, const float* v1)
{
    __asm
    {
        mov ecx, vres
        mov edx, v0
        mov ebx, v1
        fld dword ptr [edx]
        fsub dword ptr [ebx]
        fld dword ptr [edx+4]
        fsub dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fsub dword ptr [ebx+8]
        fxch st(2)
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+4]
        fstp dword ptr [ecx+8]
    }
}

// Keep the magnitude below its reciprocal until the last multiply.
#define REH2_NORMALIZE(V) \
    __asm fld dword ptr [V] \
    __asm fmul st, st \
    __asm fld dword ptr [V+4] \
    __asm fmul st, st \
    __asm faddp st(1), st \
    __asm fld dword ptr [V+8] \
    __asm fmul st, st \
    __asm faddp st(1), st \
    __asm fsqrt \
    __asm fld len \
    __asm fdiv st, st(1) \
    __asm fld dword ptr [V] \
    __asm fmul st, st(1) \
    __asm fstp dword ptr [ecx] \
    __asm fld dword ptr [V+4] \
    __asm fmul st, st(1) \
    __asm fstp dword ptr [ecx+4] \
    __asm fld dword ptr [V+8] \
    __asm fmulp st(1), st \
    __asm fstp dword ptr [ecx+8] \
    __asm fstp len

inline float vnorm(float* v0)
{
    if (v0[0] == 0.0f && v0[1] == 0.0f && v0[2] == 0.0f)
        return 0.0f;

    float len = 1.0f;
    __asm mov ecx, v0
    REH2_NORMALIZE(ecx)
    return len;
}

inline float vnorm(float* vres, const float* v0)
{
    if (v0[0] == 0.0f && v0[1] == 0.0f && v0[2] == 0.0f)
    {
        vset(vres, 0.0f, 0.0f, 0.0f);
        return 0.0f;
    }

    float len = 1.0f;
    __asm mov ecx, vres
    __asm mov edx, v0
    REH2_NORMALIZE(edx)
    return len;
}

#undef REH2_NORMALIZE

#else

inline float __stdcall fast_fabs(float fVal);

// Scalar control. The Windows helpers store all three floats before the caller
// uses them. Volatile temporaries force that rounding even when VC6 inlines
// the arithmetic. Compute all components before writing an aliased result.
inline void vabs(float* v0)
{
    v0[0] = fast_fabs(v0[0]);
    v0[1] = fast_fabs(v0[1]);
    v0[2] = fast_fabs(v0[2]);
}

inline void vadd(float* vres, const float* v0, const float* v1)
{
    volatile float x = v0[0] + v1[0];
    volatile float y = v0[1] + v1[1];
    volatile float z = v0[2] + v1[2];
    vres[0] = x;
    vres[1] = y;
    vres[2] = z;
}

inline void __fastcall vadd(float* v0, const float* v1)
{
    vadd(v0, v0, v1);
}

inline void __fastcall vsub(float* vres, const float* v0, const float* v1)
{
    volatile float x = v0[0] - v1[0];
    volatile float y = v0[1] - v1[1];
    volatile float z = v0[2] - v1[2];
    vres[0] = x;
    vres[1] = y;
    vres[2] = z;
}

inline void __fastcall vsub(float* v, const float* other)
{
    vsub(v, v, other);
}

inline void vcross(float* vres, const float* v1, const float* v0)
{
    volatile float x = v1[1] * v0[2] - v1[2] * v0[1];
    volatile float y = v1[2] * v0[0] - v1[0] * v0[2];
    volatile float z = v1[0] * v0[1] - v1[1] * v0[0];
    vres[0] = x;
    vres[1] = y;
    vres[2] = z;
}

inline float vnorm(float* v0)
{
    if (v0[0] == 0.0f && v0[1] == 0.0f && v0[2] == 0.0f)
        return 0.0f;
    double x = v0[0], y = v0[1], z = v0[2];
    double len = sqrt(x * x + y * y + z * z);
    double rlen = 1.0 / len;
    v0[0] = float(x * rlen);
    v0[1] = float(y * rlen);
    v0[2] = float(z * rlen);
    return float(len);
}

inline float vnorm(float* vres, const float* v0)
{
    if (v0[0] == 0.0f && v0[1] == 0.0f && v0[2] == 0.0f)
    {
        vset(vres, 0.0f, 0.0f, 0.0f);
        return 0.0f;
    }
    vcpy(vres, v0);
    return vnorm(vres);
}

inline void __fastcall vmmul(float* v0, const float* v1, const float* m0)
{
    // As in mreset, the X, Y and Z basis vectors start at 6, 3 and 0.
    volatile float x = v1[0] * m0[6] + v1[1] * m0[3] + v1[2] * m0[0];
    volatile float y = v1[0] * m0[7] + v1[1] * m0[4] + v1[2] * m0[1];
    volatile float z = v1[0] * m0[8] + v1[1] * m0[5] + v1[2] * m0[2];
    v0[0] = x;
    v0[1] = y;
    v0[2] = z;
}

inline void vmtmul(float* v0, const float* v1, const float* m0)
{
    volatile float x = v1[0] * m0[6] + v1[1] * m0[7] + v1[2] * m0[8];
    volatile float y = v1[0] * m0[3] + v1[1] * m0[4] + v1[2] * m0[5];
    volatile float z = v1[0] * m0[0] + v1[1] * m0[1] + v1[2] * m0[2];
    v0[0] = x;
    v0[1] = y;
    v0[2] = z;
}

inline void vmmul(float* v0, const float* m0)
{
    vmmul(v0, v0, m0);
}

inline void __fastcall vmtmul(float* v0, const float* m0)
{
    vmtmul(v0, v0, m0);
}

inline void vaddscalar(float* vres, const float* v0, const float* v1, float scalar)
{
    volatile float x = v1[0] * scalar + v0[0];
    volatile float y = v1[1] * scalar + v0[1];
    volatile float z = v1[2] * scalar + v0[2];
    vres[0] = x;
    vres[1] = y;
    vres[2] = z;
}

inline void vaddscalar(float* vres, const float* v0, float scalar)
{
    vaddscalar(vres, vres, v0, scalar);
}

#endif

inline float __stdcall fast_fabs(float fVal)
{
    unsigned int bits = *reinterpret_cast<unsigned int*>(&fVal) & 0x7fffffff;
    return *reinterpret_cast<float*>(&bits);
}

inline void CalcNormal(float* n, const float* rv0, const float* rv1, const float* rv2)
{
    float edge1[3], edge2[3];
    vsub(edge1, rv1, rv0);
    vsub(edge2, rv2, rv0);
    vcross(n, edge2, edge1);
    if (vnorm(n) < 0.99999f)
        vset(n, 0.0f, 1.0f, 0.0f);
}

#endif
