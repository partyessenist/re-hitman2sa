#include "engine/shared/dynamics1d/spring1d.h"
#include "engine/shared/dynamics1d/particle1d.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

CSpring1D::CSpring1D()
{
    m_length = 0.0f;
    m_previousLength = 0.0f;
    m_speed = 0.0f;
    m_bumpTime = 0.0f;
    m_stiffness = 0.0f;
    m_damping = 0.0f;
    m_restLength = 0.0f;
    m_parameter = 0.0f;
    m_fBumpFac = 0.0f;
    m_first = 0;
    m_second = 0;
    SetParamsHeavyCar(0.0f);
}

bool CSpring1D::Save(ZSaveGame* game)
{
    *game << m_length;
    *game << m_previousLength;
    *game << m_speed;
    *game << m_bumpTime;
    *game << m_stiffness;
    *game << m_damping;
    *game << m_restLength;
    *game << m_parameter;
    *game << m_fBumpFac;
    return true;
}

bool CSpring1D::Load(ZLoadGame* game)
{
    *game >> m_length;
    *game >> m_previousLength;
    *game >> m_speed;
    *game >> m_bumpTime;
    *game >> m_stiffness;
    *game >> m_damping;
    *game >> m_restLength;
    *game >> m_parameter;
    *game >> m_fBumpFac;
    return true;
}

void CSpring1D::Load2(CParticle1D* first, CParticle1D* second)
{
    m_first = first;
    m_second = second;
}

#define DEFINE_CAR_PARAMS(method, stiffness, damping, defaultLength) \
void CSpring1D::method(float length) \
{ \
    float rest = length; \
    if (length == 0.0f) \
        rest = defaultLength; \
    SetParams(stiffness, damping, rest); \
}

DEFINE_CAR_PARAMS(SetParamsLightCar, 25000.0f, 1000.0f, 50.0f)
DEFINE_CAR_PARAMS(SetParamsHeavyCar, 25000.0f, 2000.0f, 80.0f)
DEFINE_CAR_PARAMS(SetParamsVeryHeavyCar, 25000.0f, 2000.0f, 80.0f)
DEFINE_CAR_PARAMS(SetParamsLargeTruck, 25000.0f, 2000.0f, 80.0f)
// The earlier Windows build uses 2000 for tank damping. SLUS uses 800.
inline DEFINE_CAR_PARAMS(SetParamsTank, 12500.0f, 2000.0f, 30.0f)
#undef DEFINE_CAR_PARAMS

inline void CSpring1D::DoBump(float factor)
{
    m_fBumpFac = factor;
    m_bumpTime = 0.1f;
}

float CSpring1D::ApplyForce(float dt)
{
    m_length = GetLen();
    if (m_length == 0.0f)
        return 0.0f;
    float extension = m_length - m_restLength;
    float scale = 1.0f;
    if (m_bumpTime >= 0.0f)
    {
        m_bumpTime -= g_pSysInterface->m_frameDelta;
        if (extension < 0.0f)
            scale = m_fBumpFac;
    }
    float force = -scale * m_stiffness * extension - m_damping * m_speed * scale;
    float direction = 1.0f;
    if (m_first->m_pos - m_second->m_pos < 0.0f)
        direction = -1.0f;
    m_first->m_force += force * direction;
    m_second->m_force -= force * direction;
    m_speed = (m_length - m_previousLength) / dt;
    m_previousLength = m_length;
    return force;
}

void CSpring1D::Reset()
{
    m_length = GetLen();
    m_previousLength = m_length;
    m_speed = 0.0f;
}

inline void CSpring1D::SetSuperDamped(float period, float mass, float length, float factor)
{
    if (period == 0.0f)
        SetParams(0.0f, 0.0f, 0.0f);
    else
    {
        float omega = 6.283185307f / period;
        float damping = 2.0f * omega * mass;
        SetParams(omega * omega * mass, damping * factor, length);
    }
}

void CSpring1D::SetParams(float stiffness, float damping, float length)
{
    m_stiffness = stiffness;
    m_damping = damping;
    SetRestLen(length);
}

inline void CSpring1D::SetParams(float stiffness, float damping, float length, CParticle1D* first, CParticle1D* second)
{
    m_stiffness = stiffness;
    m_damping = damping;
    SetRestLen(length);
    m_first = first;
    m_second = second;
}

void CSpring1D::SetRestLen(float length)
{
    if (length == 0.0f)
        m_restLength = 0.1f;
    else
        m_restLength = length;
}

float CSpring1D::GetLen()
{
    return fast_fabs(m_first->m_pos - m_second->m_pos);
}

void CSpring1D::SetParticles(CParticle1D* first, CParticle1D* second)
{
    m_first = first;
    m_second = second;
    Reset();
}
