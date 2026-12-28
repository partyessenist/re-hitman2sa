#ifndef REH2_ZKEYSPACK_H
#define REH2_ZKEYSPACK_H

class ZKeysDepack
{
public:
    void DepackQ4(float* q0, float fTime, unsigned int lNrFrames,
        const char* pOffsets, const char* pTimes, const short* pKeys) const;
    void DepackV3(float* p0, float fTime, unsigned int lNrFrames,
        const char* pOffsets, const char* pTimes, const float* pKeys) const;

protected:
    int ReadOffset(const char* pOffsets, int lOffsetNr) const;
    void DepackQuatKey(float* q0, const short* pQuatKey) const;
};

#endif
