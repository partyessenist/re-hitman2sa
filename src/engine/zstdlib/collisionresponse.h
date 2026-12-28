#ifndef REH2_COLLISIONRESPONSE_H
#define REH2_COLLISIONRESPONSE_H

class CCollisionResponse
{
    float m_fInvMass1;
    float m_fInvMass2;

public:
    CCollisionResponse();
    bool Init(float fMass1, float fMass2);
    void Collide(float* vVel1, float* vVel2, float* vContactNormal, float fElasticity);
};

#endif
