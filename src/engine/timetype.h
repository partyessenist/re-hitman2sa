#ifndef REH2_ENGINE_TIMETYPE_H
#define REH2_ENGINE_TIMETYPE_H

// Signed fixed-point seconds with ten fractional bits.
#define REH2_TIME_FRACTION_BITS 10
#define REH2_TICKS_PER_SECOND (1 << REH2_TIME_FRACTION_BITS)

class TIMETYPE
{
public:
    TIMETYPE() : secs(0) {}
    TIMETYPE(const TIMETYPE& other) : secs(other.secs) {}
    explicit TIMETYPE(int seconds) : secs(seconds << REH2_TIME_FRACTION_BITS) {}
    explicit TIMETYPE(float value);
#ifdef REH2_INLINE_TIME_CONVERSION
    static __forceinline TIMETYPE FromSeconds(float value)
#else
    static TIMETYPE FromSeconds(float value)
#endif
    {
        TIMETYPE result;
        result.secs = static_cast<int>(value * REH2_TICKS_PER_SECOND);
        return result;
    }

    TIMETYPE& operator=(const TIMETYPE& other)
    {
        if (this != &other)
            secs = other.secs;
        return *this;
    }

    int secs;
};

// VC6 inlines this addition in event constructors. The renderer and sound module call it out of line.
#if defined(REH2_RENDER_D3D) || defined(REH2_OUT_OF_LINE_TIME_ADD)
TIMETYPE __fastcall operator+(const TIMETYPE& first, const TIMETYPE& second);
#else
#include "timetype.inl"
#endif

TIMETYPE __fastcall operator*(const TIMETYPE& first, const TIMETYPE& second);

#ifdef REH2_INLINE_TIME_CONVERSION
#include "timetype_float.inl"
#endif

inline TIMETYPE __fastcall operator+(const TIMETYPE& now, float seconds)
{
#ifdef REH2_INLINE_TIME_CONVERSION
    return now + TIMETYPE(seconds);
#else
    return now + TIMETYPE::FromSeconds(seconds);
#endif
}

#endif
