#include "fuzzy.h"

static inline float FrameDifference(const TIMETYPE& time, float low)
{
    return AsSeconds(time - low);
}

inline Fuzzy ActorFuzzyState::membership(TIMETYPE time, float low, float high)
{
    float seconds = FrameDifference(time, low);
    const float length = high - low;
    Fuzzy result(seconds / length);
    return result;
}

// Both versions compute the first endpoint but pass the original start
// to membership. VC6 removes the unused sum from the standalone copy.
inline Fuzzy ActorFuzzyState::fade(TIMETYPE start, float begin, float end)
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    (void)(start + begin);
    float low = AsSeconds(start + end);
    return membership(now, low, AsSeconds(start));
}
