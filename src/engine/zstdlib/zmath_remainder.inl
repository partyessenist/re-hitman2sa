#include "engine/zstdlib/zmath.h"
#include <math.h>

// Provisional name. The Windows helper issues one partial remainder and
// leaves its result in ST(0). For large exponent gaps this can differ
// from fmod, which completes the reduction.
float __fastcall FloatRemainder(float value, float divisor)
{
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
    __asm
    {
        fld divisor
        fld value
        fprem
        fstp st(1)
    }
#else
    return static_cast<float>(fmod(value, divisor));
#endif
}
