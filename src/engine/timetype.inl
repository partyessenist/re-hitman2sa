#ifndef REH2_RENDER_D3D
inline
#endif
TIMETYPE __fastcall operator+(const TIMETYPE& first, const TIMETYPE& second)
{
    TIMETYPE result;
    result.secs = first.secs + second.secs;
    return result;
}
