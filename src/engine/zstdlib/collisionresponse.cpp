#include "collisionresponse.h"
#include "zmath_inline.h"

CCollisionResponse::CCollisionResponse()
{
    m_fInvMass1 = m_fInvMass2 = 1.0f;
}

bool CCollisionResponse::Init(float fMass1, float fMass2)
{
    if (fMass1 <= 0.0001f)
        m_fInvMass1 = 10000.0f;
    else if (fMass1 >= 10000.0f)
        m_fInvMass1 = 0.0f;
    else
        m_fInvMass1 = 1.0f / fMass1;

    if (fMass2 <= 0.0001f)
        m_fInvMass2 = 10000.0f;
    else if (fMass2 >= 10000.0f)
        m_fInvMass2 = 0.0f;
    else
        m_fInvMass2 = 1.0f / fMass2;

    if (m_fInvMass1 + m_fInvMass2 < 0.0001f)
    {
        m_fInvMass1 = m_fInvMass2 = 1.0f;
        return false;
    }
    return true;
}

void CCollisionResponse::Collide(float* vVel1, float* vVel2, float* vContactNormal, float fElasticity)
{
    vnorm(vContactNormal);
    float d1 = vdot(vVel1, vContactNormal);
    float d2 = vdot(vVel2, vContactNormal);
    float v = (d1 * m_fInvMass2 + d2 * m_fInvMass1) / (m_fInvMass1 + m_fInvMass2);
    vaddscalar(vVel1, vContactNormal, v - d1);
    vaddscalar(vVel2, vContactNormal, v - d2);
}
