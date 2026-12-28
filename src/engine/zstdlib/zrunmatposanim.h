#ifndef REH2_ZRUNMATPOSANIM_H
#define REH2_ZRUNMATPOSANIM_H

#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"

class CHUNKFILE;
class ZSaveGame;
class ZLoadGame;

#pragma pack(push, 1)
class ZRunMatPosAnim
{
public:
    enum { ChunkName = 'KEYS' };

    void Save(ZSaveGame*);
    void Load(ZLoadGame*);
    void Create(CHUNKFILE* pChunkFile, TIMETYPE fTime, bool bLoop, V1 fFPS);
    void SetChunkFile(CHUNKFILE* pChunkFile);
    V1 GetAnimEndTime() const;
    V1 Run(TIMETYPE fTime, float* m0, float* p0, float fMaxKeyDist) const;
    void SetStartTime(TIMETYPE fStartTime);
    void SetFrameStart(int lFrameStart);
    void SetFrameEnd(int lFrameEnd);

private:
    struct SWFCKeys
    {
        int m_lNrFrames;
        int m_lStart;
        int m_lEnd;
        int m_lStep;
        unsigned int m_lOffsetsQ4;
        unsigned int m_lTimesQ4;
        unsigned int m_lKeysQ4;
        unsigned int m_lOffsetsV3;
        unsigned int m_lTimesV3;
        unsigned int m_lKeysV3;
    };

    SWFCKeys* Keys() const;

protected:
    TIMETYPE m_fStTime;
    V1 m_fFPS;
    bool m_bLoop;
    CHUNKFILE* m_pChunkFile;
    float m_fFrameStart;
    float m_fFrameEnd;
};
#pragma pack(pop)

#endif
