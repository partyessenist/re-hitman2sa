#include "engine/shared/vehicles/wheel.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/shared/vehicles/vehicleangles.h"

CWheel::CWheel()
{
    m_state = Rolling;
    SetParamsHeavyCar();
}

bool CWheel::Save(ZSaveGame* game)
{
    *game << m_pos;
    game->Add(&m_state, sizeof(m_state));
    *game << m_radius;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_geom);
    *game << m_horizontalPos;
    *game << m_driven;
    *game << m_spinAccel;
    *game << m_lockAccel;
    *game << m_yOffset;
    return true;
}

bool CWheel::Load(ZLoadGame* game)
{
    *game >> m_pos;
    game->Get(&m_state, sizeof(m_state));
    *game >> m_radius;
    unsigned int ref;
    *game >> ref;
    m_geom = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    *game >> m_horizontalPos;
    *game >> m_driven;
    *game >> m_spinAccel;
    *game >> m_lockAccel;
    *game >> m_yOffset;
    return true;
}

inline void CWheel::Load2()
{
}

#define DEFINE_CAR_PARAMS(method, spinAccel) \
void CWheel::method() \
{ \
    m_spinAccel = spinAccel; \
    m_lockAccel = -500.0f; \
    m_yOffset = -4.0f; \
}

DEFINE_CAR_PARAMS(SetParamsLightCar, 200.0f)
DEFINE_CAR_PARAMS(SetParamsHeavyCar, 300.0f)
DEFINE_CAR_PARAMS(SetParamsVeryHeavyCar, 500.0f)
DEFINE_CAR_PARAMS(SetParamsLargeTruck, 500.0f)
#undef DEFINE_CAR_PARAMS

// SLUS 0x382520 uses a positive vertical offset for the tank.
inline void CWheel::SetParamsTank()
{
    m_spinAccel = 500.0f;
    m_lockAccel = -500.0f;
    m_yOffset = 10.0f;
}

void CWheel::Init(const ZGROUP* parent, ZBaseGeom* geom, bool driven)
{
    m_driven = driven;
    m_geom = geom;
    OriginInLocal(m_pos, m_geom, parent);
    vcpy(m_horizontalPos, m_pos);
    m_horizontalPos[1] = 0.0f;
    float size[3];
    m_geom->GetSize(size);
    m_radius = size[2];
}

void CWheel::Revolve(float speed, float acceleration)
{
    float axis[3] = { 1.0f, 0.0f, 0.0f };
    float dt = g_pSysInterface->m_frameDelta;
    float angle = speed * dt;
    angle /= m_radius;
    if (acceleration <= m_lockAccel)
    {
        angle = 0.0f;
        m_state = Locked;
    }
    else if (acceleration >= m_spinAccel && m_driven)
    {
        angle *= 1.0f + acceleration / m_spinAccel;
        m_state = Spinning;
    }
    else
        m_state = Rolling;
    float mat[9], rotation[9];
    m_geom->GetMat(mat);
    LoadRotationAxisAngle(rotation, axis, angle);
    mmmul(mat, rotation);
    m_geom->SetMatSimple(mat);
}

CWheel::RevolveState CWheel::GetRevolveState()
{
    return m_state;
}

void CWheel::SetYPos(float y)
{
    m_pos[1] = m_yOffset + m_radius + y;
    m_geom->SetPosSimple(m_pos);
}

CSteeringWheel::CSteeringWheel()
{
    m_angle = 0.0f;
    m_target = 0.0f;
    SetParamsHeavyCar();
}

bool CSteeringWheel::Save(ZSaveGame* game)
{
    *game << m_pos;
    *game << m_group;
    *game << m_horizontalPos;
    m_wheel.Save(game);
    return true;
}

bool CSteeringWheel::Load(ZLoadGame* game)
{
    *game >> m_pos;
    *game >> reinterpret_cast<ZGEOM*&>(m_group);
    *game >> m_horizontalPos;
    m_wheel.Load(game);
    return true;
}

inline void CSteeringWheel::Load2()
{
}

void CSteeringWheel::SetParamsLightCar()
{
    m_wheel.SetParamsLightCar();
}

void CSteeringWheel::SetParamsHeavyCar()
{
    m_wheel.SetParamsHeavyCar();
}

void CSteeringWheel::SetParamsVeryHeavyCar()
{
    m_wheel.SetParamsVeryHeavyCar();
}

void CSteeringWheel::SetParamsLargeTruck()
{
    m_wheel.SetParamsLargeTruck();
}

void CSteeringWheel::Init(const ZGROUP* parent, ZGROUP* group, bool driven)
{
    m_group = group;
    OriginInLocal(m_pos, m_group, parent);
    vcpy(m_horizontalPos, m_pos);
    m_horizontalPos[1] = 0.0f;
    ZGEOM* wheel = m_group->FindGeom("Wheel*", 0);
    m_wheel.Init(m_group, wheel->m_pBaseGeom, driven);
}

void CSteeringWheel::Revolve(float speed, float acceleration)
{
    m_wheel.Revolve(speed, acceleration);
}

inline CWheel::RevolveState CSteeringWheel::GetRevolveState()
{
    return m_wheel.m_state;
}

void CSteeringWheel::SetYPos(float y)
{
    m_pos[1] = m_wheel.m_yOffset + m_wheel.m_radius + y;
    m_group->m_pBaseGeom->SetPosSimple(m_pos);
}

void CSteeringWheel::SetTurnAngle(float angle)
{
    float axis[3] = { 0.0f, 1.0f, 0.0f };
    float clamped = angle;
    REH2_LIMIT_VEHICLE_ANGLE(clamped);
    float mat[9];
    LoadRotationAxisAngle(mat, axis, clamped);
    m_group->m_pBaseGeom->SetMatSimple(mat);
}

void CSteeringWheel::SetNextTurnAngle(float angle)
{
    if (PullVehicleAngle(m_angle, m_target))
        m_target = angle;
    SetTurnAngle(m_angle);
}
