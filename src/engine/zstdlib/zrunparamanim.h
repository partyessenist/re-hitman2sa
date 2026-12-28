#ifndef REH2_ZRUNPARAMANIM_H
#define REH2_ZRUNPARAMANIM_H

#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/reftab.h"

class CHUNKFILE;
class ZLoadGame;
class ZSaveGame;

#pragma pack(push, 1)
class ZRunParamAnim
{
public:
    enum { ChunkName = 0x80004 };
    enum { CameraFOV = 0x100001, LightMultiplier = 0x100002 };

    virtual ~ZRunParamAnim();
    virtual bool Create(CHUNKFILE* pChunkFile, bool bLoop, V1 fFps);
    virtual void CreateAnims(CHUNKFILE* pChunkFile);
    virtual V1 Run(TIMETYPE lTime);
    virtual bool Key(int lId, float& Value);
    virtual void Load(ZLoadGame*);
    virtual void Save(ZSaveGame*);

protected:
    struct SKey
    {
        int lFrameNo;
    };

    struct SFloatKey : SKey
    {
        float fVal;
    };

    struct SParamAnim
    {
        int m_lKeySize;
        int m_lId;
        SKey* m_pFirstKey;
        SKey* m_pLastKey;
        SKey* m_pZero;
        SKey* m_pOne;

        SKey* Offset(SKey* key, int index) const
        {
            return reinterpret_cast<SKey*>(reinterpret_cast<char*>(key) + index * m_lKeySize);
        }
    };

    struct SParamAnimFloat : SParamAnim
    {
        float fValue;
    };

    void CreateAnim(CHUNKFILE* pChunkFile, unsigned int lChunkId);
    void GetKeys(SParamAnim* pAnim);

    int m_lStartFrameNo;
    int m_lEndFrameNo;
    REFTAB32 m_rtParamTab;
    V1 m_fFps;
    bool m_bLoop;
    float m_fFrameNr;
};
#pragma pack(pop)

#endif
