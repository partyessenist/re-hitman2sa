#ifndef REH2_ZMATH_ROUNDING_H
#define REH2_ZMATH_ROUNDING_H

#if !defined(_MSC_VER) || !defined(_M_IX86) || defined(REH2_VECTOR_SCALAR)
#include <math.h>
#include <float.h>
#endif

// Keep the half-step and rounding in one x87 expression. Converting the
// sum to double before FRNDINT can change a tie at extended precision.
static inline float RoundInCurrentMode(float value, float bias, bool ceiling)
{
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
    __asm fld value
    if (ceiling)
    {
        __asm fadd bias
    }
    else
    {
        __asm fsub bias
    }
    __asm frndint
#else
    double biased = ceiling ? static_cast<double>(value) + bias : static_cast<double>(value) - bias;
    double integer;
    double fraction = modf(biased, &integer);
    switch (_controlfp(0, 0) & _MCW_RC)
    {
    case _RC_DOWN:
        return static_cast<float>(floor(biased));
    case _RC_UP:
        return static_cast<float>(ceil(biased));
    case _RC_CHOP:
        return static_cast<float>(integer);
    }
    if (fabs(fraction) > 0.5 || (fabs(fraction) == 0.5 && fmod(integer, 2.0) != 0.0))
        integer += fraction < 0 ? -1.0 : 1.0;
    return static_cast<float>(integer);
#endif
}

// Windows emits a separate writable half-step in each first caller unit.
inline float RoundInCurrentMode(float value, bool ceiling)
{
    static float floorBias = 0.5f;
    static float ceilBias = 0.5f;
    if (ceiling)
        return RoundInCurrentMode(value, ceilBias, true);
    return RoundInCurrentMode(value, floorBias, false);
}

#if defined(REH2_FLOAT_FLOOR)
float __fastcall float_floor(float value)
{
    return RoundInCurrentMode(value, false);
}
#endif

#if defined(REH2_FLOAT_CEIL)
float __fastcall float_ceil(float value)
{
    return RoundInCurrentMode(value, true);
}
#endif

#endif
