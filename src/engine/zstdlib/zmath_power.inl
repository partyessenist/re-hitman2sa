#include "zmath.h"
#include <math.h>
#include <string.h>

// Read the sign even for negative zero. Copying the unsigned mask to
// a signed word preserves the Windows AND before the arithmetic shift.
static inline int PowerSign(const float& value)
{
    unsigned int bits;
    memcpy(&bits, &value, sizeof(bits));
    bits &= 0x80000000u;
    int signBit;
    memcpy(&signBit, &bits, sizeof(signBit));
    return (signBit >> 31) | 1;
}

// The x86 stack operands require an actual call, including in the
// numerical control where the definition precedes its caller.
#pragma auto_inline(off)

// Windows uses a single partial remainder to split exponent * log2(abs(base)).
float __fastcall SignedPower(float base, float exponent)
{
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
    // Both floats follow the return address. The temporary integer sign
    // remains on the stack through the calculation and shifts both slots.
    enum
    {
        BaseSlot = sizeof(void*),
        ExponentSlot = BaseSlot + sizeof(float),
        SignSize = sizeof(int)
    };
    __asm
    {
        mov eax, [esp + BaseSlot]
        and eax, 80000000h
        sar eax, 31
        or eax, 1
        push eax
        fild dword ptr [esp]
        fld dword ptr [esp + SignSize + ExponentSlot]
        fld dword ptr [esp + SignSize + BaseSlot]
        fmul st, st(2)
        fyl2x
        fld1
        fld st(1)
        fprem
        fsub st(2), st
        f2xm1
        faddp st(1), st
        fxch st(1)
        fld1
        fscale
        fstp st(1)
        fmulp st(1), st
        fmulp st(1), st
        add esp, SignSize
    }
#else
    int sign = PowerSign(base);
    return static_cast<float>(sign * pow(sign * base, exponent));
#endif
}

#pragma auto_inline(on)
