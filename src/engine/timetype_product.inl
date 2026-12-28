#include "timetype_math.inl"

#ifndef REH2_RENDER_D3D
inline
#endif
TIMETYPE __fastcall operator*(const TIMETYPE& first, const TIMETYPE& second)
{
    return MultiplyTime(first, second);
}
