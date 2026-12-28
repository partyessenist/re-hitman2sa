#ifndef REH2_ZMATH_X87_H
#define REH2_ZMATH_X87_H

#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)

inline void vabs(float* v0)
{
    __asm
    {
        mov ecx, v0
        mov eax, 7fffffffh
        and [ecx], eax
        and [ecx+4], eax
        and [ecx+8], eax
    }
}

inline void vcross(float* vres, const float* v1, const float* v0)
{
    // SLUS calls the left vector v1 and the right vector v0.
    // FSUBRP reverses the products. EBX supplies the left vector.
    __asm
    {
        mov ecx, vres
        mov edx, v0
        mov ebx, v1
        fld dword ptr [edx+4]
        fmul dword ptr [ebx+8]
        fld dword ptr [edx+8]
        fmul dword ptr [ebx]
        fld dword ptr [edx]
        fmul dword ptr [ebx+4]
        fld dword ptr [edx+8]
        fmul dword ptr [ebx+4]
        fld dword ptr [edx]
        fmul dword ptr [ebx+8]
        fld dword ptr [edx+4]
        fmul dword ptr [ebx]
        fxch st(2)
        fsubrp st(5), st
        fsubrp st(3), st
        fsubrp st(1), st
        fxch st(2)
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+4]
        fstp dword ptr [ecx+8]
    }
}

// EBX is the base and also the destination in the in-place overload.
#define REH2_ADD_SCALED(D) \
    __asm fld dword ptr [ecx] \
    __asm fmul scalar \
    __asm fld dword ptr [ecx+4] \
    __asm fmul scalar \
    __asm fld dword ptr [ecx+8] \
    __asm fmul scalar \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx] \
    __asm fxch st(1) \
    __asm fadd dword ptr [ebx+4] \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx+8] \
    __asm fxch st(1) \
    __asm fstp dword ptr [D] \
    __asm fxch st(1) \
    __asm fstp dword ptr [D+4] \
    __asm fstp dword ptr [D+8]

inline void vaddscalar(float* vres, const float* v0, const float* v1, float scalar)
{
    __asm mov ebx, v0
    __asm mov ecx, v1
    __asm mov edx, vres
    REH2_ADD_SCALED(edx)
}

inline void vaddscalar(float* vres, const float* v0, float scalar)
{
    __asm mov ebx, vres
    __asm mov ecx, v0
    REH2_ADD_SCALED(ebx)
}

#undef REH2_ADD_SCALED

// The projection loop already has the first component in ST(0).
// Each group of three byte offsets selects one dot product. Leave
// all three results on the x87 stack for the caller.
#define REH2_TRANSFORM_PRODUCTS(V, M, A, B, C, D, E, F, G, H, I) \
    __asm fmul dword ptr [M+A] \
    __asm fld dword ptr [V+4] \
    __asm fmul dword ptr [M+B] \
    __asm fld dword ptr [V+8] \
    __asm fmul dword ptr [M+C] \
    __asm fxch st(1) \
    __asm faddp st(2), st \
    __asm fld dword ptr [V] \
    __asm fmul dword ptr [M+D] \
    __asm fxch st(1) \
    __asm faddp st(2), st \
    __asm fld dword ptr [V+4] \
    __asm fmul dword ptr [M+E] \
    __asm fld dword ptr [V+8] \
    __asm fmul dword ptr [M+F] \
    __asm fxch st(1) \
    __asm faddp st(2), st \
    __asm fld dword ptr [V] \
    __asm fmul dword ptr [M+G] \
    __asm fxch st(1) \
    __asm faddp st(2), st \
    __asm fld dword ptr [V+4] \
    __asm fmul dword ptr [M+H] \
    __asm fld dword ptr [V+8] \
    __asm fmul dword ptr [M+I] \
    __asm fxch st(1) \
    __asm faddp st(2), st \
    __asm fxch st(3) \
    __asm fxch st(1) \
    __asm faddp st(3), st

// All four matrix overloads write through ECX, which may alias V.
#define REH2_TRANSFORM(V, M, A, B, C, D, E, F, G, H, I) \
    __asm fld dword ptr [V] \
    REH2_TRANSFORM_PRODUCTS(V, M, A, B, C, D, E, F, G, H, I) \
    __asm fstp dword ptr [ecx] \
    __asm fstp dword ptr [ecx+4] \
    __asm fstp dword ptr [ecx+8]

inline void vmmul(float* v0, const float* m0)
{
    __asm mov ecx, v0
    __asm mov edx, m0
    REH2_TRANSFORM(ecx, edx, 24, 12, 0, 28, 16, 4, 32, 20, 8)
}

inline void __fastcall vmtmul(float* v0, const float* m0)
{
    __asm mov ecx, v0
    __asm mov edx, m0
    REH2_TRANSFORM(ecx, edx, 24, 28, 32, 12, 16, 20, 0, 4, 8)
}

#endif

#endif
