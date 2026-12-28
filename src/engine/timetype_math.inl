#if !defined(REH2_TIMETYPE_MATH_INL) || defined(REH2_DEFINE_TIME_SUBTRACTION)
#include "timetype.h"

// ZPlayer includes the same body after MovementControl.
#ifdef REH2_OUT_OF_LINE_TIME_SUBTRACTION
TIMETYPE __fastcall operator-(const TIMETYPE& a, const TIMETYPE& b);
#else
#ifndef REH2_DEFINE_TIME_SUBTRACTION
inline
#endif
TIMETYPE __fastcall operator-(const TIMETYPE& a, const TIMETYPE& b)
{
    TIMETYPE result;
    result.secs = a.secs - b.secs;
    return result;
}
#endif
#endif

#ifndef REH2_TIMETYPE_MATH_INL
#define REH2_TIMETYPE_MATH_INL

// VC6 schedules x87 consumers differently if the conversion of ticks is implicit.
inline float AsSeconds(const TIMETYPE& value)
{
    float ticks = value.secs;
    return ticks / REH2_TICKS_PER_SECOND;
}

// StartAnim expands the product. Other callers use the separate operator*.
inline TIMETYPE MultiplyTime(const TIMETYPE& first, const TIMETYPE& second)
{
    TIMETYPE result;
    result.secs = static_cast<int>((static_cast<__int64>(first.secs) * second.secs) >> REH2_TIME_FRACTION_BITS);
    return result;
}

inline TIMETYPE __fastcall operator-(const TIMETYPE& time, float seconds)
{
    return time - TIMETYPE::FromSeconds(seconds);
}

inline bool operator>(const TIMETYPE& first, const TIMETYPE& second)
{
    return first.secs > second.secs;
}
inline float FrameDifference(const TIMETYPE& first, const TIMETYPE& second)
{
    return (first.secs - second.secs) * (1.0f / REH2_TICKS_PER_SECOND);
}

// The left operand accumulates ticks. The result uses the integer seconds constructor.
inline TIMETYPE __fastcall operator+=(TIMETYPE& first, const TIMETYPE& second)
{
    return TIMETYPE(first.secs += second.secs);
}

#endif
