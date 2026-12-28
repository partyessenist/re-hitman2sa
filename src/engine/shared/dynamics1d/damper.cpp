#include "engine/shared/dynamics1d/damper.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include <math.h>

CDamper::CDamper()
{
    m_lower.SetMass(20.0f);
    m_upper.SetMass(200.0f);
    SetParamsHeavyCar(0.0f);
    m_gravityScale = 1.0f;
    m_lines = new REFTAB(1);
    m_boxes = new REFTAB(1);
}

bool CDamper::Save(ZSaveGame* game)
{
    *game << m_pos;
    *game << m_gravityScale;
    *game << m_compressed;
    *game << m_gravity;
    *game << m_minLength;
    *game << m_maxLength;
    *game << m_compressionThreshold;
    m_spring.Save(game);
    m_lower.Save(game);
    m_upper.Save(game);
    return true;
}

bool CDamper::Load(ZLoadGame* game)
{
    *game >> m_pos;
    *game >> m_gravityScale;
    *game >> m_compressed;
    *game >> m_gravity;
    *game >> m_minLength;
    *game >> m_maxLength;
    *game >> m_compressionThreshold;
    m_spring.Load(game);
    m_lower.Load(game);
    m_upper.Load(game);
    Load2();
    return true;
}

inline void CDamper::Load2()
{
    m_spring.Load2(&m_lower, &m_upper);
}

CDamper::~CDamper()
{
    DeleteDebugGeom();
    delete m_lines;
    delete m_boxes;
}

// The four car and truck presets share the same particle settings. Heavy, very heavy and
// large-truck springs also use the same stiffness, damping and rest length.
#define DEFINE_CAR_PARAMS(method, gravity, minLength, maxLength, threshold) \
void CDamper::method(float length) \
{ \
    m_gravity = gravity; \
    m_minLength = minLength; \
    m_maxLength = maxLength; \
    m_compressionThreshold = threshold; \
    m_lower.method(); \
    m_upper.method(); \
    m_spring.method(length); \
}

DEFINE_CAR_PARAMS(SetParamsLightCar, -1000.0f, 40.0f, 120.0f, 60.0f)
DEFINE_CAR_PARAMS(SetParamsHeavyCar, -1000.0f, 40.0f, 140.0f, 60.0f)
DEFINE_CAR_PARAMS(SetParamsVeryHeavyCar, -1500.0f, 40.0f, 140.0f, 85.0f)
DEFINE_CAR_PARAMS(SetParamsLargeTruck, -1500.0f, 40.0f, 140.0f, 85.0f)
inline DEFINE_CAR_PARAMS(SetParamsTank, -1500.0f, 30.0f, 130.0f, 60.0f)
#undef DEFINE_CAR_PARAMS

void CDamper::Init(const float* pos)
{
    vcpy(m_pos, pos);
    m_lower.InitPos(m_pos[1] - m_spring.m_restLength);
    m_lower.InitGroundPos(FindGround(m_pos[1]));
    m_upper.InitPos(m_pos[1]);
    m_spring.SetParticles(&m_lower, &m_upper);
}

void CDamper::InitAtGround(const float* pos)
{
    vcpy(m_pos, pos);
    float ground = FindGround(m_pos[1]);
    m_lower.InitPos(ground);
    m_lower.InitGroundPos(ground);
    float strength = fast_fabs(m_gravity);
    float stiffness = m_spring.m_stiffness;
    float force = strength * m_upper.GetMass();
    float compression = force / stiffness;
    if (compression < 0.0f)
        compression = 0.0f;
    else if (static_cast<double>(m_spring.m_restLength) < compression)
        compression = m_spring.m_restLength;
    m_pos[1] = ground + (m_spring.m_restLength - compression);
    m_upper.InitPos(m_pos[1]);
    m_spring.SetParticles(&m_lower, &m_upper);
    m_spring.Reset();
}

void CDamper::SetHorizontalPos(const float* pos)
{
    m_pos[0] = pos[0];
    m_pos[2] = pos[2];
}

inline void CDamper::AdjustPos(const float* pos)
{
    vcpy(m_pos, pos);
}

inline void CDamper::AdjustYPos(float y)
{
    double delta = fabs(y - m_upper.m_pos);
    if (delta > 0.0)
    {
        float length = m_spring.GetLen();
        if (length < m_minLength)
            length = m_minLength;
        else if (length > m_maxLength)
            length = m_maxLength;
        m_lower.SetPos(y - length);
        if (delta > 80.0)
        {
            m_upper.SetPos(y);
            m_pos[1] = m_upper.m_pos;
            m_spring.Reset();
        }
    }
}

void CDamper::SetGroundAndHorSpeed(float speed, bool update, float y)
{
    float ground = -1e38f;
    if (update)
        ground = FindGround(y);
    m_lower.SetGroundAndHorSpeed(ground, speed);
}

void CDamper::DynamicsTimeStep(float dt)
{
    float lower = m_gravity * m_gravityScale;
    float upper = m_gravity * m_gravityScale;
    m_lower.m_force = lower * m_lower.GetMass();
    m_upper.m_force = upper * m_upper.GetMass();
    m_spring.ApplyForce(dt);
    m_lower.EulerG(dt);
    m_upper.Euler(dt);
    SatisfyConstraints();
}

void CDamper::SatisfyConstraints()
{
    float length = m_upper.m_pos - m_lower.m_pos;
    if (length < 0.1)
        length = 0.1f;
    m_compressed = false;
    if (length <= m_compressionThreshold)
        m_compressed = true;
    float target;
    if (length < m_minLength)
        target = m_minLength;
    else if (length > m_maxLength)
        target = m_maxLength;
    else
        return;
    if (length != 0.0f)
    {
        float delta = length - target;
        float lowerWeight = m_lower.m_invMass;
        if (delta < 0.0f && m_lower.AtMinPos())
            lowerWeight = 0.0f;
        float correction = delta / ((lowerWeight + m_upper.m_invMass) * length);
        m_lower.m_pos += lowerWeight * correction * length;
        m_upper.m_pos -= m_upper.m_invMass * correction * length;
    }
}

inline float CDamper::GetLowerYPos()
{
    return m_lower.m_pos;
}

float CDamper::GetUpperYPos()
{
    return m_upper.m_pos;
}

void CDamper::GetLowerPos(float (&pos)[3])
{
    pos[0] = m_pos[0];
    pos[1] = m_lower.m_pos;
    pos[2] = m_pos[2];
}

inline void CDamper::GetUpperPos(float (&pos)[3])
{
    pos[0] = m_pos[0];
    pos[1] = m_upper.m_pos;
    pos[2] = m_pos[2];
}

float CDamper::FindGround(float y)
{
    vcpy(m_collision.m_coli.lp, m_pos);
    m_collision.m_coli.lp[1] = y;
    vset(m_collision.m_coli.ln, 0.0f, -2000.0f, 0.0f);
    m_collision.m_coli.m_bBothSides = false;
    m_collision.m_coli.t = 1.0f;
    if (m_collision.CheckCollision())
        return m_collision.m_coli.cp[1];
    return m_collision.m_coli.lp[1] + m_collision.m_coli.ln[1];
}

inline void CDamper::DebugShowDamper(int color)
{
    float matrix[9], lower[3], upper[3];
    mreset(matrix);
    float size[3] = { 10.0f, 10.0f, 10.0f };
    GetLowerPos(lower);
    GetUpperPos(upper);
    DeleteDebugGeom();
    m_boxes->Add(g_pSysInterface->m_engine->m_pRoot->AddBox(matrix, lower, size, color, false));
    m_boxes->Add(g_pSysInterface->m_engine->m_pRoot->AddBox(matrix, upper, size, color, false));
    m_lines->Add(g_pSysInterface->m_engine->m_pRoot->AddLine(lower, upper, color));
}

void CDamper::DeleteDebugGeom()
{
    RefRun it;
    if (m_lines)
    {
        m_lines->RunInitNxtRef(&it);
        unsigned int line = m_lines->RunNxtRef(&it);
        while (it._RunPtr)
        {
            g_pSysInterface->m_engine->m_pRoot->RemoveLine(line);
            line = m_lines->RunNxtRef(&it);
        }
    }
    m_lines->Clear();
    if (m_boxes)
    {
        m_boxes->RunInitNxtRef(&it);
        unsigned int box = m_boxes->RunNxtRef(&it);
        while (it._RunPtr)
        {
            g_pSysInterface->m_engine->m_pRoot->RemoveBox(box);
            box = m_boxes->RunNxtRef(&it);
        }
    }
    m_boxes->Clear();
}
