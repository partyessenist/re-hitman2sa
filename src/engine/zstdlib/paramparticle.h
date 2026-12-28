#ifndef REH2_PARAMPARTICLE_H
#define REH2_PARAMPARTICLE_H

#include "zmath_types.h"

class ZSaveGame;
class ZLoadGame;

// SLUS_203.74 paramparticle.cpp, FDR 1768, type 603.
class ZParamParticle
{
public:
    void Init(const float* vPos0, const float* vVel0, const float* vGrav, float fDrag, float fTime0);
    void GetPos(float* vPos, float fTime) const;
    void GetVel(float* vVel, float fTime) const;
    void GetPosVel(float* vPos, float* vVel, float fTime) const;
    void Save(ZSaveGame* pSaveGame);
    void Load(ZLoadGame* pLoadGame);

private:
    V3 m_vScaledGrav;
    float m_fDrag;
    V3 m_vC1;
    V3 m_vC2;
    float m_fTime0;
};

#endif
