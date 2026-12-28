#ifndef REH2_ZMATH_LOGARITHMS_H
#define REH2_ZMATH_LOGARITHMS_H

#include "zmath.h"
#include <math.h>

// Windows keeps the base-two result on the x87 stack. In the decimal
// case the final division uses the active precision and rounding mode.
static inline float Logarithm(float value, bool decimal)
{
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
    // Each branch ends in x87 code. With the load before the conditional,
    // VC6 can reload the input instead of returning the base-two result.
#define REH2_X87_LOAD_LOG2(input) \
    __asm fld1 \
    __asm fld input \
    __asm fyl2x
    if (decimal)
    {
        REH2_X87_LOAD_LOG2(value)
        __asm fldl2t
        __asm fdivp st(1), st(0)
    }
    else
    {
        REH2_X87_LOAD_LOG2(value)
    }
#undef REH2_X87_LOAD_LOG2
#else
    if (decimal)
        return static_cast<float>(log10(value));
    return static_cast<float>(log(value) / log(2.0));
#endif
}

#ifdef REH2_LOG_BASE_TWO
float __fastcall LogBaseTwo(float value)
{
    return Logarithm(value, false);
}
#endif

#ifdef REH2_SOUND_LOG10
float __fastcall SoundLog10(float value)
{
    return Logarithm(value, true);
}
#endif

#endif
