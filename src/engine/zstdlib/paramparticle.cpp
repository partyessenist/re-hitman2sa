#include "paramparticle.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "zmath.h"
#include "zmath_inline.h"
#include <math.h>
#include "engine/zstdlib/paramparticle_inline.h"

void ZParamParticle::Save(ZSaveGame* pSaveGame)
{
    *pSaveGame << m_vScaledGrav;
    *pSaveGame << m_fDrag;
    *pSaveGame << m_vC1;
    *pSaveGame << m_vC2;
    *pSaveGame << m_fTime0;
}

void ZParamParticle::Load(ZLoadGame* pLoadGame)
{
    *pLoadGame >> m_vScaledGrav;
    *pLoadGame >> m_fDrag;
    *pLoadGame >> m_vC1;
    *pLoadGame >> m_vC2;
    *pLoadGame >> m_fTime0;
}

void ZParamParticle::Init(const float* vPos0, const float* vVel0,
    const float* vGrav, float fDrag, float fTime0)
{
    m_fDrag = fDrag;
    m_fTime0 = fTime0;
    if (m_fDrag < 0.0f)
        m_fDrag = 0.0f;
    if (m_fDrag >= REH2_PARTICLE_DRAG_THRESHOLD)
    {
        float invDrag = 1.0f / m_fDrag;
        vscalar(m_vScaledGrav, vGrav, invDrag);
        REH2_PARTICLE_COEFFICIENTS(m_vC1, m_vC2, vPos0, vVel0, m_vScaledGrav, invDrag);
    }
    else
    {
        vcpy(m_vC2, vVel0);
        vcpy(m_vC1, vPos0);
        vscalar(m_vScaledGrav, vGrav, 0.5f);
    }
}

void ZParamParticle::GetPos(float* vPos, float fTime) const
{
    fTime -= m_fTime0;
    if (m_fDrag >= REH2_PARTICLE_DRAG_THRESHOLD)
    {
        float decay = (float)exp(-m_fDrag * fTime);
        REH2_PARTICLE_POS(vPos, m_vC1, m_vC2, m_vScaledGrav, decay, fTime);
    }
    else
    {
        REH2_PARTICLE_POS(vPos, m_vC1, m_vC2, m_vScaledGrav, fTime, fTime * fTime);
    }
}

void ZParamParticle::GetVel(float* vVel, float fTime) const
{
    fTime -= m_fTime0;
    if (m_fDrag >= REH2_PARTICLE_DRAG_THRESHOLD)
        vaddscalar(vVel, m_vScaledGrav, m_vC2, -m_fDrag * (float)exp(-m_fDrag * fTime));
    else
        vaddscalar(vVel, m_vC2, m_vScaledGrav, 2.0f * fTime);
}

void ZParamParticle::GetPosVel(float* vPos, float* vVel, float fTime) const
{
    fTime -= m_fTime0;
    if (m_fDrag >= REH2_PARTICLE_DRAG_THRESHOLD)
    {
        float decay = (float)exp(-m_fDrag * fTime);
        REH2_PARTICLE_POS(vPos, m_vC1, m_vC2, m_vScaledGrav, decay, fTime);
        vaddscalar(vVel, m_vScaledGrav, m_vC2, -m_fDrag * decay);
    }
    else
    {
        REH2_PARTICLE_POS(vPos, m_vC1, m_vC2, m_vScaledGrav, fTime, fTime * fTime);
        vaddscalar(vVel, m_vC2, m_vScaledGrav, 2.0f * fTime);
    }
}

// SLUS zero word. Its Windows presence, type and position are inferred.
int Link_ZParamParticle = 0;
