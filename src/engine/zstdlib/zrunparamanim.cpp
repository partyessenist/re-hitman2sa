#include "engine/zstdlib/zrunparamanim.h"
#include "engine/zstdlib/chunk.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/module_new.h"

void ZRunParamAnim::Save(ZSaveGame* pSaveGame)
{
    *pSaveGame << m_fFps;
    *pSaveGame << m_bLoop;
    *pSaveGame << m_fFrameNr;
}

void ZRunParamAnim::Load(ZLoadGame* pLoadGame)
{
    *pLoadGame >> m_fFps;
    *pLoadGame >> m_bLoop;
    *pLoadGame >> m_fFrameNr;
}

ZRunParamAnim::~ZRunParamAnim()
{
    REFTAB* anims = &m_rtParamTab;
    if (anims)
    {
        RefRun RRun;
        REH2_FOR_EACH_REF(anims, RRun, r)
            delete reinterpret_cast<SParamAnimFloat*>(r);
    }
}

bool ZRunParamAnim::Create(CHUNKFILE* pChunkFile, bool bLoop, V1 fFps)
{
    m_fFps = fFps;
    m_bLoop = bLoop;
    CreateAnims(pChunkFile);
    return true;
}

void ZRunParamAnim::CreateAnims(CHUNKFILE* pChunkFile)
{
    int* pData = static_cast<int*>(pChunkFile->Data());
    m_lStartFrameNo = pData[0];
    m_lEndFrameNo = pData[1];
    CreateAnim(pChunkFile, CameraFOV);
    CreateAnim(pChunkFile, LightMultiplier);
}

void ZRunParamAnim::CreateAnim(CHUNKFILE* pChunkFile, unsigned int lChunkId)
{
    CHUNKFILE* pFile = pChunkFile->FindChild(lChunkId);
    if (!pFile)
        return;

    int lNoKeys = pFile->CountData();
    char* pData = static_cast<char*>(pFile->Data());
    SParamAnim* pAnim = 0;
    switch (lChunkId)
    {
    case CameraFOV:
    case LightMultiplier:
        pAnim = new SParamAnimFloat;
        pAnim->m_lKeySize = sizeof(SFloatKey);
        break;
    }
    if (pAnim)
    {
        pAnim->m_lId = lChunkId;
        pAnim->m_pFirstKey = reinterpret_cast<SKey*>(pData);
        pAnim->m_pLastKey = pAnim->Offset(pAnim->m_pFirstKey, lNoKeys - 1);
        pAnim->m_pZero = pAnim->m_pFirstKey;
        pAnim->m_pOne = pAnim->Offset(pAnim->m_pFirstKey, 1);
        m_rtParamTab.Add(reinterpret_cast<unsigned int>(pAnim));
    }
}

V1 ZRunParamAnim::Run(TIMETYPE lTime)
{
    // Keep ten fractional bits for ticks and ten more for FPS.
    enum { FrameBits = 2 * REH2_TIME_FRACTION_BITS };
    __int64 lCurTime = (__int64)(lTime.secs * m_fFps * REH2_TICKS_PER_SECOND);
    if (!m_bLoop && (lCurTime >> FrameBits) > m_lEndFrameNo)
        return -1.0f;
    m_fFrameNr = (float)(lCurTime % (m_lEndFrameNo << FrameBits)) / (1 << FrameBits);
    REFTAB* anims = &m_rtParamTab;
    if (anims)
    {
        RefRun RRun;
        REH2_FOR_EACH_REF(anims, RRun, rCurrent)
        {
            SParamAnim* pAnim = reinterpret_cast<SParamAnim*>(rCurrent);
            GetKeys(pAnim);
            switch (pAnim->m_lId)
            {
            case CameraFOV:
            case LightMultiplier:
                {
                    const SFloatKey* left = static_cast<const SFloatKey*>(pAnim->m_pZero);
                    const SFloatKey* right = static_cast<const SFloatKey*>(pAnim->m_pOne);
                    V1 fFrameDelta = right->lFrameNo - (float)left->lFrameNo;
                    V1 t = (m_fFrameNr - left->lFrameNo) / fFrameDelta;
                    static_cast<SParamAnimFloat*>(pAnim)->fValue = left->fVal + t * (right->fVal - left->fVal);
                }
                break;
            }
        }
    }
    return m_fFrameNr;
}

bool ZRunParamAnim::Key(int lId, float& Value)
{
    REFTAB* anims = &m_rtParamTab;
    if (anims)
    {
        RefRun RRun;
        REH2_FOR_EACH_REF(anims, RRun, rCurrent)
        {
            SParamAnim* pAnim = reinterpret_cast<SParamAnim*>(rCurrent);
            if (lId == pAnim->m_lId)
            {
                Value = static_cast<SParamAnimFloat*>(pAnim)->fValue;
                return true;
            }
        }
    }
    return false;
}

void ZRunParamAnim::GetKeys(SParamAnim* pAnim)
{
    // The Windows sampler takes the key before the first frame at or after m_fFrameNr.
    pAnim->m_pOne = pAnim->m_pFirstKey;
    while (pAnim->m_pOne->lFrameNo < m_fFrameNr)
    {
        pAnim->m_pOne = pAnim->Offset(pAnim->m_pOne, 1);
        if (pAnim->m_pOne == pAnim->m_pLastKey)
            break;
    }
    pAnim->m_pZero = pAnim->Offset(pAnim->m_pOne, -1);
}

// SLUS zero word. Its Windows presence, type and position are inferred.
int Link_ZRunParamAnim = 0;
