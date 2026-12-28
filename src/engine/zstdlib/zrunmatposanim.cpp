#include "zrunmatposanim.h"
#include "chunk.h"
#include "zkeyspack.h"
#include "zmath.h"
#include "zmath_types.h"
#include "zmath_inline.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

void ZRunMatPosAnim::Save(ZSaveGame* pSaveGame)
{
    *pSaveGame << m_fStTime;
    *pSaveGame << m_fFPS;
    *pSaveGame << m_bLoop;
    *pSaveGame << m_fFrameStart;
    *pSaveGame << m_fFrameEnd;
}

void ZRunMatPosAnim::Load(ZLoadGame* pLoadGame)
{
    *pLoadGame >> m_fStTime;
    *pLoadGame >> m_fFPS;
    *pLoadGame >> m_bLoop;
    *pLoadGame >> m_fFrameStart;
    *pLoadGame >> m_fFrameEnd;
    if (m_pChunkFile)
    {
        SetFrameStart((int)m_fFrameStart);
        SetFrameEnd((int)m_fFrameEnd);
    }
}

void ZRunMatPosAnim::Create(CHUNKFILE* pChunkFile, TIMETYPE fTime, bool bLoop, V1 fFPS)
{
    m_pChunkFile = pChunkFile;
    m_fStTime = fTime;
    m_bLoop = bLoop;
    m_fFPS = fFPS;
    SetFrameStart(0);
    SetFrameEnd(-1);
}

void ZRunMatPosAnim::SetChunkFile(CHUNKFILE* pChunkFile)
{
    m_pChunkFile = pChunkFile;
}

inline ZRunMatPosAnim::SWFCKeys* ZRunMatPosAnim::Keys() const
{
    return static_cast<SWFCKeys*>(m_pChunkFile->Data());
}

V1 ZRunMatPosAnim::GetAnimEndTime() const
{
    if (!m_pChunkFile)
        return 0.0f;
    SWFCKeys* pKeys = Keys();
    return (float)pKeys->m_lEnd;
}

V1 ZRunMatPosAnim::Run(TIMETYPE fTime, float* m0, float* p0, float fMaxKeyDist) const
{
    if (!m_pChunkFile)
    {
        mreset(m0);
        vset(p0, 0.0f, 0.0f, 0.0f);
        return 0.0f;
    }

    bool bReverse = false;
    if (m_fFrameStart > m_fFrameEnd)
        bReverse = true;
    SWFCKeys* pKeys = Keys();
    bool bReachedEnd = false;
    unsigned int lNrFrames = pKeys->m_lNrFrames;
    TIMETYPE RunTime;
    RunTime.secs = fTime.secs - m_fStTime.secs;
    __int64 lRunTime = RunTime.secs;
    if (lRunTime < 0)
        lRunTime = 0;

    __int64 lFps = (__int64)m_fFPS;
    __int64 lFrameNr;
    if (bReverse)
        lFrameNr = (int)(m_fFrameStart * REH2_TICKS_PER_SECOND) - lRunTime * lFps;
    else
        lFrameNr = (int)(m_fFrameStart * REH2_TICKS_PER_SECOND) + lRunTime * lFps;

    const char* pStaticBuffer = g_pSysInterface->m_engine->GetStaticBuffer();
    const short* pKeysQ4 = reinterpret_cast<const short*>(pStaticBuffer + pKeys->m_lKeysQ4);
    const char* pOffsetsQ4 = pStaticBuffer + pKeys->m_lOffsetsQ4;
    const char* pTimesQ4 = pStaticBuffer + pKeys->m_lTimesQ4;
    const float* pKeysV3 = reinterpret_cast<const float*>(pStaticBuffer + pKeys->m_lKeysV3);
    const char* pOffsetsV3 = pStaticBuffer + pKeys->m_lOffsetsV3;
    const char* pTimesV3 = pStaticBuffer + pKeys->m_lTimesV3;

    float fFrameNr = 0.0f;
    if ((!m_bLoop && lFrameNr >= m_fFrameEnd * REH2_TICKS_PER_SECOND && !bReverse) ||
        (!m_bLoop && lFrameNr <= m_fFrameEnd * REH2_TICKS_PER_SECOND && bReverse))
    {
        bReachedEnd = true;
        fFrameNr = m_fFrameEnd;
    }
    else
    {
        float span = m_fFrameEnd - m_fFrameStart;
        if (span != 0.0f)
        {
            lFrameNr -= (__int64)(m_fFrameStart * (double)REH2_TICKS_PER_SECOND);
            // The signed remainder uses a whole-frame period, even in reverse.
            unsigned __int64 frames = (__int64)span;
            lFrameNr %= (__int64)(frames << REH2_TIME_FRACTION_BITS);
            fFrameNr = lFrameNr * (1.0f / REH2_TICKS_PER_SECOND);
        }
        if (bReverse)
            fFrameNr += m_fFrameEnd;
        else
            fFrameNr += m_fFrameStart;
    }

    fFrameNr = (fFrameNr - pKeys->m_lStart) / pKeys->m_lStep;
    if (fFrameNr > lNrFrames - 1)
        fFrameNr = (float)(lNrFrames - 1);

    ZKeysDepack KeysDepack;
    Q4 q0;
    KeysDepack.DepackV3(p0, fFrameNr, lNrFrames, pOffsetsV3, pTimesV3, pKeysV3);
    KeysDepack.DepackQ4(q0, fFrameNr, lNrFrames, pOffsetsQ4, pTimesQ4, pKeysQ4);
    quattomat(m0, q0);
    if (bReachedEnd)
        return m_bLoop ? m_fFrameStart : -1.0f;
    return fFrameNr;
}

void ZRunMatPosAnim::SetStartTime(TIMETYPE fStartTime)
{
    m_fStTime = fStartTime;
}

void ZRunMatPosAnim::SetFrameStart(int lFrameStart)
{
    if (m_pChunkFile)
    {
        SWFCKeys* pKeys = Keys();
        if (lFrameStart < pKeys->m_lStart)
            lFrameStart = pKeys->m_lStart;
        else if (lFrameStart > pKeys->m_lEnd)
            lFrameStart = pKeys->m_lEnd;
        m_fFrameStart = (float)lFrameStart;
    }
}

void ZRunMatPosAnim::SetFrameEnd(int lFrameEnd)
{
    if (m_pChunkFile)
    {
        SWFCKeys* pKeys = Keys();
        if (lFrameEnd < pKeys->m_lStart || lFrameEnd > pKeys->m_lEnd)
            lFrameEnd = pKeys->m_lEnd;
        m_fFrameEnd = (float)lFrameEnd;
    }
}
