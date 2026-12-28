#include "zhash.h"
#include "zmath.h"
#include "rotate.h"

#define REH2_INLINE_MODULE_OPERATORS
#include "engine/system/module_delete.h"
#undef REH2_INLINE_MODULE_OPERATORS

ZHashBase::ZHashBase(unsigned int size)
{
    m_aTaken = 0;
    m_lSize = 0;
    m_lCount = 0;
    m_lLongestSequence = 0;
    if (size < 32)
        size = 32;
    m_lMinSize = 1;
    m_lMinSize = 1u << (int)LogBaseTwo((float)(size + 1));
    if (m_lMinSize < size)
        m_lMinSize <<= 1;
}

ZHashBase::~ZHashBase()
{
    delete[] m_aTaken;
}

void ZHashBase::Grow()
{
    SetSize(m_lSize * 2);
}

// SLUS retains these operations. There are no separate retail entries.
inline void ZHashBase::Shrink()
{
    if (m_lSize > m_lMinSize && m_lSize > 32)
        SetSize(m_lSize >> 1);
}

inline void ZHashBase::SetMinSize(unsigned int size)
{
    if (size < 32)
        size = 32;
    unsigned int minimum = 1u << (unsigned int)LogBaseTwo((float)(size + 1));
    if (minimum < size)
        minimum <<= 1;
    if (minimum >= m_lCount)
    {
        m_lMinSize = minimum;
        SetSize(minimum);
    }
}

unsigned int ZHashBase::hf1(unsigned int value) const
{
    // Take the low word of the first product and the high word of the second.
    const int multiplier = static_cast<int>(0x9E3779B9u);
    unsigned __int64 key = static_cast<unsigned __int64>(value) * multiplier;
    return (unsigned int)(((key & 0xFFFFFFFFu) * m_lSize) >> 32);
}

unsigned int ZHashBase::hf2(unsigned int value) const
{
    return value | 1;
}

inline void ZHashBase::Copy(const ZHashBase* source)
{
    memset(GetArray(), 0, m_lSize * NodeSize());
    memset(m_aTaken, 0, TakenBytes());
    if (m_lSize != source->m_lSize)
        SetSize(source->m_lSize);
    memcpy(GetArray(), source->GetArray(), m_lSize * NodeSize());
    memcpy(m_aTaken, source->m_aTaken, TakenBytes());
    m_lCount = source->Count();
    m_lLongestSequence = source->LongestSeq();
}

#pragma inline_depth(0)
void __fastcall StrToI64(const char* const& key, unsigned int& first, unsigned int& second)
{
    const char* text = key;
    unsigned int count = strlen(text);
    first = second = 0;
    while (count--)
    {
        first ^= *text;
        first = RotateLeft(first, 8);
        second ^= *text;
        second = RotateLeft(second, 9);
        ++text;
    }
}
#pragma inline_depth()
