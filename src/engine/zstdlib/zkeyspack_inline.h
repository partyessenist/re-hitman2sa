#ifndef REH2_ZKEYSPACK_INLINE_H
#define REH2_ZKEYSPACK_INLINE_H

#include "engine/system/module_debug.h"

// Offset zero is implicit. Binding the table pointer by reference keeps
// both VC6 callers' load order for the three-byte field window.
static __forceinline int ReadPackedOffset(const char* const& pOffsets, int lOffsetNr,
    int lNrBits, int lAndValue)
{
    --lOffsetNr;
    int lSourceBit = lOffsetNr * lNrBits;
    int lSourceOffset = lSourceBit >> 3;
    const unsigned char* pSource = reinterpret_cast<const unsigned char*>(pOffsets + 1 + lSourceOffset);
    int lPosKeyNr = (pSource[0] << 24) | (pSource[1] << 16) | (pSource[2] << 8);
    return (lPosKeyNr >> (32 - (lSourceBit & 7) - lNrBits)) & lAndValue;
}

template<class T>
static inline void DepackQuatComponents(float* q0, const T* pQuatKey, float scale)
{
    q0[0] = pQuatKey[0] * scale;
    q0[1] = pQuatKey[1] * scale;
    q0[2] = pQuatKey[2] * scale;
    q0[3] = pQuatKey[3] * scale;
}

static inline void DepackShortQuatKey(float* q0, const short* pQuatKey)
{
    DepackQuatComponents(q0, pQuatKey, 1.0f / 32512.0f);
}

static inline V1 KeyFraction(V1 time, int current, int first, int next)
{
    if (next <= current)
        ModuleDebugBreak();
    return (time - first) / (next - first);
}

#endif
