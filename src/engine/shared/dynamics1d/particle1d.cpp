#include "engine/shared/dynamics1d/particle1d.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

CParticle1D::CParticle1D()
{
    m_pos = 0.0f;
    m_speed = 0.0f;
    m_force = 0.0f;
    m_groundPos = -1e38f;
    m_lastBumpTime = 0.0f;
    m_horSpeed = 0.0f;
    m_groundDelta = 0.0f;
    m_groundSpeed = 0.0f;
    SetParamsHeavyCar();
}

bool CParticle1D::Save(ZSaveGame* game)
{
    *game << m_pos;
    *game << m_speed;
    *game << m_force;
    *game << m_groundPos;
    *game << m_lastBumpTime;
    *game << m_horSpeed;
    *game << m_groundDelta;
    *game << m_groundSpeed;
    *game << m_invMass;
    *game << m_bumpClearance;
    *game << m_parameterA;
    *game << m_parameterB;
    *game << m_bumpThreshold;
    *game << m_bumpDelay;
    return true;
}

bool CParticle1D::Load(ZLoadGame* game)
{
    *game >> m_pos;
    *game >> m_speed;
    *game >> m_force;
    *game >> m_groundPos;
    *game >> m_lastBumpTime;
    *game >> m_horSpeed;
    *game >> m_groundDelta;
    *game >> m_groundSpeed;
    *game >> m_invMass;
    *game >> m_bumpClearance;
    *game >> m_parameterA;
    *game >> m_parameterB;
    *game >> m_bumpThreshold;
    *game >> m_bumpDelay;
    return true;
}

inline void CParticle1D::Load2()
{
}

#define DEFINE_CAR_PARAMS(method, delay) \
void CParticle1D::method() \
{ \
    m_parameterA = 0.5f; \
    m_bumpClearance = -1.0f; \
    m_parameterB = 0.01f; \
    m_bumpThreshold = 3.0f; \
    m_bumpDelay = delay; \
}

DEFINE_CAR_PARAMS(SetParamsLightCar, 0.75f)
DEFINE_CAR_PARAMS(SetParamsHeavyCar, 0.75f)
DEFINE_CAR_PARAMS(SetParamsVeryHeavyCar, 0.75f)
DEFINE_CAR_PARAMS(SetParamsLargeTruck, 0.75f)
inline DEFINE_CAR_PARAMS(SetParamsTank, 0.25f)
#undef DEFINE_CAR_PARAMS

void CParticle1D::InitPos(float pos)
{
    m_pos = pos;
    m_lastBumpTime = (g_pSysInterface->m_frameTime.secs -
                      TIMETYPE::FromSeconds(m_bumpDelay).secs) * (1.0f / 1024.0f);
    m_speed = 0.0f;
}

void CParticle1D::InitGroundPos(float pos)
{
    m_groundPos = pos;
    m_groundDelta = 0.0f;
    m_groundSpeed = 0.0f;
    m_horSpeed = 0.0f;
}

void CParticle1D::SetGroundAndHorSpeed(float ground, float speed)
{
    m_groundDelta = 0.0f;
    m_groundSpeed = 0.0f;
    if (ground != -1e38f)
    {
        float dt = g_pSysInterface->m_frameDelta;
        if (dt <= 0.0f)
            dt = 0.01f;
        m_groundDelta = ground - m_groundPos;
        if (fast_fabs(m_groundDelta) > 0.1f)
            m_groundSpeed = m_groundDelta / dt;
        m_groundPos = ground;
    }
    m_horSpeed = speed;
}

inline void CParticle1D::SetHorSpeed(float speed)
{
    m_horSpeed = speed;
}

void CParticle1D::Euler(float dt)
{
    Integrate(dt);
}

void CParticle1D::EulerG(float dt)
{
    Integrate(dt);
    if (m_pos - m_groundPos <= 1.0f / 8192.0f)
        m_pos = m_groundPos;
}

inline float CParticle1D::DetectBump()
{
    float speed = 0.0f;
    m_bumpDelay = 0.1f;
    if (m_pos - m_groundPos <= m_bumpClearance && m_groundDelta >= m_bumpThreshold &&
        g_pSysInterface->m_frameTime.secs - TIMETYPE::FromSeconds(m_lastBumpTime).secs >
            TIMETYPE::FromSeconds(m_bumpDelay).secs)
        speed = m_groundSpeed;
    return speed;
}

bool CParticle1D::AtMinPos()
{
    return m_groundPos + 0.1f >= m_pos;
}

inline void CParticle1D::SetPos(float pos)
{
    m_pos = pos;
}

inline void CParticle1D::SetSpd(float speed)
{
    m_speed = speed;
}

void CParticle1D::SetMass(float mass)
{
    if (mass == 1e38f)
        m_invMass = 0.0f;
    else if (mass == 0.0f)
        m_invMass = 1e38f;
    else
        m_invMass = 1.0f / mass;
}

float CParticle1D::GetMass()
{
    if (m_invMass > 0.0f)
        return 1.0f / m_invMass;
    return 1e38f;
}

inline float CParticle1D::GetGroundPos()
{
    return m_groundPos;
}
