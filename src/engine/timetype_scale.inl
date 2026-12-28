#ifndef REH2_TIMETYPE_SCALE_INL
#define REH2_TIMETYPE_SCALE_INL

#include "timetype.h"

static __forceinline TIMETYPE operator*(float scale, const TIMETYPE& value)
{
    return TIMETYPE(TIMETYPE(scale) * value);
}

#endif
