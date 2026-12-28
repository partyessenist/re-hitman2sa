#ifdef REH2_INLINE_TIME_CONVERSION
inline
#endif
TIMETYPE::TIMETYPE(float value)
{
    TIMETYPE converted;
    converted.secs = static_cast<int>(value * REH2_TICKS_PER_SECOND);
    secs = converted.secs;
}
