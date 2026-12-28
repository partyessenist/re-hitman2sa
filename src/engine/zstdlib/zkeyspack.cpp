#include "zkeyspack.h"
#include "zmath.h"
#include "zmath_types.h"
#include "zmath_inline.h"
#include "zkeyspack_inline.h"

void ZKeysDepack::DepackQ4(float* q0, float fTime, unsigned int lNrFrames,
                           const char* pOffsets, const char* pTimes, const short* pKeys) const
{
    int lTime = (int)fTime;
    int lQuatKeyNr = ReadOffset(pOffsets, lTime);
    int lQuatKeyFrame = ReadOffset(pTimes, lQuatKeyNr);
    const short* pQuatKey = pKeys + lQuatKeyNr * 4;
    DepackQuatKey(q0, pQuatKey);
    if (lTime < (int)lNrFrames - 1)
    {
        int lNextQuatKeyFrame = ReadOffset(pTimes, lQuatKeyNr + 1);
        Q4 q1;
        DepackQuatKey(q1, pQuatKey + 4);
        float t = KeyFraction(fTime, lTime, lQuatKeyFrame, lNextQuatKeyFrame);
        if (t != 0.0f)
            qpul(q0, q0, q1, t);
    }
}

void ZKeysDepack::DepackV3(float* p0, float fTime, unsigned int lNrFrames,
                           const char* pOffsets, const char* pTimes, const float* pKeys) const
{
    int lTime = (int)fTime;
    int lPosKeyNr = ReadOffset(pOffsets, lTime);
    int lPosKeyFrame = ReadOffset(pTimes, lPosKeyNr);
    const float* pPosKey = pKeys + lPosKeyNr * 3;
    vcpy(p0, pPosKey);
    if (lTime < (int)lNrFrames - 1)
    {
        int lNextPosKeyFrame = ReadOffset(pTimes, lPosKeyNr + 1);
        float t = KeyFraction(fTime, lTime, lPosKeyFrame, lNextPosKeyFrame);
        if (t != 0.0f)
            vpul(p0, p0, pPosKey + 3, t);
    }
}

int ZKeysDepack::ReadOffset(const char* pOffsets, int lOffsetNr) const
{
    if (!lOffsetNr)
        return 0;
    int lNrBits = pOffsets[0];
    int lAndValue = (1 << lNrBits) - 1;
    return ReadPackedOffset(pOffsets, lOffsetNr, lNrBits, lAndValue);
}

void ZKeysDepack::DepackQuatKey(float* q0, const short* pQuatKey) const
{
    DepackShortQuatKey(q0, pQuatKey);
}
