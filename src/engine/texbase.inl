#ifndef REH2_TEXBASE_INL
#define REH2_TEXBASE_INL

#include "engine/system/sysinterface.h"
#include "engine/texbase.h"

// The negative path subtracts one even for exact integer coordinates.
static inline float WrapTextureCoordinate(float value)
{
    return value < 0.0f ? value - (static_cast<int>(value) - 1) : value - static_cast<int>(value);
}

static inline float WrapTextureCoordinate(const TIMETYPE& time)
{
    return WrapTextureCoordinate(time.secs * (1.0f / REH2_TICKS_PER_SECOND));
}

inline TIMETYPE __fastcall AddTextureOffset(float offset, const TIMETYPE& value)
{
    TIMETYPE result;
    result.secs = TIMETYPE::FromSeconds(offset).secs + value.secs;
    return result;
}

// RenderD3DResource includes the fixed-point definitions after BindBucketTexture.
inline TIMETYPE MultiplyTime(const TIMETYPE& first, const TIMETYPE& second);

inline TIMETYPE __fastcall ScaleTextureTime(float speed, const TIMETYPE& time)
{
    TIMETYPE rate = TIMETYPE::FromSeconds(speed);
    return MultiplyTime(rate, time);
}

inline float ZTextureBase::GetOffsetX() const
{
    if (m_fMoveSpeed[0] == 0.0f)
        return m_fOffset[0];
    // The inlined X path calls both fixed-point operators out of line.
#pragma inline_depth(0)
    float value = AddTextureOffset(m_fOffset[0],
        ScaleTextureTime(m_fMoveSpeed[0], g_pSysInterface->m_frameTime)).secs * (1.0f / REH2_TICKS_PER_SECOND);
#pragma inline_depth()
    return WrapTextureCoordinate(value);
}

inline float ZTextureBase::GetOffsetY() const
{
    if (m_fMoveSpeed[1] == 0.0f)
        return m_fOffset[1];
    float value = AddTextureOffset(m_fOffset[1],
        ScaleTextureTime(m_fMoveSpeed[1], g_pSysInterface->m_frameTime)).secs * (1.0f / REH2_TICKS_PER_SECOND);
    return WrapTextureCoordinate(value);
}

#endif
