#include "engine/shared/vehicles/undercarriagecar.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/shared/vehicles/vehicleangles.h"

CUnderCarriageCar::CUnderCarriageCar()
{
    m_frontCount = 0;
    m_rearCount = 0;
    m_nextFront = 0;
    m_roll = 0.0f;
    m_tilt = 0.0f;
    m_track = 0.0f;
    m_wheelbase = 0.0f;
    m_nextRear = 1;
}

bool CUnderCarriageCar::Save(ZSaveGame* game)
{
    *game << m_pos;
    *game << m_mat;
    *game << m_tilt;
    *game << m_targetTilt;
    *game << m_roll;
    *game << m_targetRoll;
    *game << m_nextFront;
    *game << m_nextRear;
    *game << m_lastUpdate;
    *game << m_dir;
    *game << m_previousDir;
    *game << m_probeHeight;
    *game << m_speed;
    *game << m_acceleration;
    *game << m_turn;
    *game << m_turnRate;
    *game << m_steering;
    *game << m_direction;
    *game << m_compression;
    *game << m_body;
    *game << m_frontCount;
    *game << m_rearCount;
    *game << m_accelScale;
    *game << m_turnScale;
    *game << m_timeStep;
    *game << m_frontOffset;
    *game << m_rearOffset;
    *game << m_track;
    *game << m_wheelbase;
    for (int i = 0; i < 4; ++i)
        m_front[i].Save(game);
    for (int j = 0; j < 4; ++j)
        m_rear[j].Save(game);
    for (int k = 0; k < 4; ++k)
        m_steeringWheels[k].Save(game);
    for (int l = 0; l < 4; ++l)
        m_wheels[l].Save(game);
    return true;
}

bool CUnderCarriageCar::Load(ZLoadGame* game)
{
    *game >> m_pos;
    *game >> m_mat;
    *game >> m_tilt;
    *game >> m_targetTilt;
    *game >> m_roll;
    *game >> m_targetRoll;
    *game >> m_nextFront;
    *game >> m_nextRear;
    *game >> m_lastUpdate;
    *game >> m_dir;
    *game >> m_previousDir;
    *game >> m_probeHeight;
    *game >> m_speed;
    *game >> m_acceleration;
    *game >> m_turn;
    *game >> m_turnRate;
    *game >> m_steering;
    *game >> m_direction;
    *game >> m_compression;
    *game >> reinterpret_cast<ZGEOM*&>(m_body);
    *game >> m_frontCount;
    *game >> m_rearCount;
    *game >> m_accelScale;
    *game >> m_turnScale;
    *game >> m_timeStep;
    *game >> m_frontOffset;
    *game >> m_rearOffset;
    *game >> m_track;
    *game >> m_wheelbase;
    for (int i = 0; i < 4; ++i)
        m_front[i].Load(game);
    for (int j = 0; j < 4; ++j)
        m_rear[j].Load(game);
    for (int k = 0; k < 4; ++k)
        m_steeringWheels[k].Load(game);
    for (int l = 0; l < 4; ++l)
        m_wheels[l].Load(game);
    return true;
}

inline void CUnderCarriageCar::Load2()
{
}

void CUnderCarriageCar::Init(ZGROUP* body, ECarType type, float length)
{
    m_body = body;
    m_roll = 0.0f;
    m_tilt = 0.0f;
    m_body->GetRootTM(m_mat, m_pos);
    InitWheels();
    switch (type)
    {
    case LightCar:
        SetParamsLightCar(length);
        break;
    case HeavyCar:
        SetParamsHeavyCar(length);
        break;
    case VeryHeavyCar:
        SetParamsVeryHeavyCar(length);
        break;
    case LargeTruck:
        SetParamsLargeTruck(length);
        break;
    }
    InitGlobalDamperPositions();
    m_lastUpdate = g_pSysInterface->m_frameTime;
}

// All four setters are named on PS2. The Windows switch has four call
// sites but the final two reach the same method. Their PS2 constants and
// the associated damper and wheel profiles coincide.
#define DEFINE_CAR_PARAMS(method) \
void CUnderCarriageCar::method(float length) \
{ \
    m_accelScale = 400.0f; \
    m_turnScale = REH2_RADIANS(60.0f); \
    m_timeStep = 0.002f; \
    for (int i = 0; i < m_frontCount; ++i) \
    { \
        m_front[i].method(length); \
        m_steeringWheels[i].method(); \
    } \
    for (int j = 0; j < m_rearCount; ++j) \
    { \
        m_rear[j].method(length); \
        m_wheels[j].method(); \
    } \
}

DEFINE_CAR_PARAMS(SetParamsLightCar)
DEFINE_CAR_PARAMS(SetParamsHeavyCar)
DEFINE_CAR_PARAMS(SetParamsVeryHeavyCar)
DEFINE_CAR_PARAMS(SetParamsLargeTruck)
#undef DEFINE_CAR_PARAMS

void CUnderCarriageCar::InitPosDir(const float* pos, const float* dir)
{
    vcpy(m_pos, pos);
    vcpy(m_dir, dir);
    m_dir[1] = 0.0f;
    vcpy(m_previousDir, m_dir);
    createmat(m_mat, m_dir, 0);
    m_body->SetRootTM(m_mat, m_pos);
    InitGlobalDamperPositions();
    UpdateYPos();
    CalcRollAndTilt();
    GetMat(m_mat, m_dir, m_roll, m_tilt);
    m_body->SetRootTM(m_mat, m_pos);
    UpdateWheelsYPos();
    m_body->SetRootTM(m_mat, m_pos);
    m_lastUpdate = g_pSysInterface->m_frameTime;
}

void CUnderCarriageCar::InitGlobalDamperPositions()
{
    float point[3];
    for (int i = 0; i < m_frontCount; ++i)
    {
        vcpy(point, m_steeringWheels[i].m_horizontalPos);
        m_body->GetRootPoint(point);
        m_front[i].InitAtGround(point);
    }
    for (int j = 0; j < m_rearCount; ++j)
    {
        vcpy(point, m_wheels[j].m_horizontalPos);
        m_body->GetRootPoint(point);
        m_rear[j].InitAtGround(point);
    }
}

void CUnderCarriageCar::FrameUpdate(float* matrix, float* position, const float* pos, const float* dir,
    float speed, float acceleration, float steering, float direction)
{
    if (g_pSysInterface->m_frameDelta == 0.0f)
        return;
    m_pos[0] = pos[0];
    m_pos[2] = pos[2];
    m_probeHeight = pos[1] + 150.0f;
    vcpy(m_previousDir, m_dir);
    vcpy(m_dir, dir);
    m_dir[1] = 0.0f;
    m_speed = speed;
    m_acceleration = acceleration;
    m_steering = steering;
    m_direction = direction;
    m_turn = vangle(m_previousDir, m_dir);
    float cross[3];
    vcross(cross, m_previousDir, m_dir);
    if (cross[1] < 0.0f)
        m_turn = -m_turn;
    m_turnRate = m_turn / g_pSysInterface->m_frameDelta;
    SetGroundForDampers();
    UpdateAccelAndTurn();
    SetGlobalHorizontalDamperPositions();
    DynamicsFrameUpdate();
    UpdateWheelsYPos();
    RevolveWheels();
    CorrectReversedDampers();
    mcpy(matrix, m_mat);
    vcpy(position, m_pos);
}

void CUnderCarriageCar::GetMatPos(float (&matrix)[9], float (&position)[3])
{
    mcpy(matrix, m_mat);
    vcpy(position, m_pos);
}

void CUnderCarriageCar::GetRootPoint(float (&point)[3])
{
    vmmul(point, m_mat);
    vadd(point, m_pos);
}

void CUnderCarriageCar::GetLocalPoint(float (&point)[3])
{
    vsub(point, m_pos);
    vmtmul(point, m_mat);
}

void CUnderCarriageCar::InitWheels()
{
    m_frontCount = 0;
    m_rearCount = 0;
    // Names determine fixed slots. The active counts drive later iteration.
    for (ZBaseGeom* geom = m_body->m_first; geom; geom = geom->Next)
    {
        if (striwcmp(geom->Name(), "*FrontLeft_01*") == 0)
        {
            m_steeringWheels[0].Init(m_body, static_cast<ZGROUP*>(geom->m_pExtraGeom), true);
            ++m_frontCount;
        }
        else if (striwcmp(geom->Name(), "*FrontRight_01*") == 0)
        {
            m_steeringWheels[1].Init(m_body, static_cast<ZGROUP*>(geom->m_pExtraGeom), true);
            ++m_frontCount;
        }
        else if (striwcmp(geom->Name(), "*FrontLeft_02*") == 0)
        {
            m_steeringWheels[2].Init(m_body, static_cast<ZGROUP*>(geom->m_pExtraGeom), true);
            ++m_frontCount;
        }
        else if (striwcmp(geom->Name(), "*FrontRight_02*") == 0)
        {
            m_steeringWheels[3].Init(m_body, static_cast<ZGROUP*>(geom->m_pExtraGeom), true);
            ++m_frontCount;
        }
        else if (striwcmp(geom->Name(), "*BackLeft_01*") == 0)
        {
            m_wheels[0].Init(m_body, geom, true);
            ++m_rearCount;
        }
        else if (striwcmp(geom->Name(), "*BackRight_01*") == 0)
        {
            m_wheels[1].Init(m_body, geom, true);
            ++m_rearCount;
        }
        else if (striwcmp(geom->Name(), "*BackLeft_02*") == 0)
        {
            m_wheels[2].Init(m_body, geom, true);
            ++m_rearCount;
        }
        else if (striwcmp(geom->Name(), "*BackRight_02*") == 0)
        {
            m_wheels[3].Init(m_body, geom, true);
            ++m_rearCount;
        }
    }
    if (m_frontCount == 2)
        m_frontOffset = m_steeringWheels[0].m_horizontalPos[2];
    else if (m_frontCount == 4)
        m_frontOffset = (m_steeringWheels[0].m_horizontalPos[2] + m_steeringWheels[2].m_horizontalPos[2]) * 0.5f;
    if (m_rearCount == 2)
        m_rearOffset = -m_wheels[0].m_horizontalPos[2];
    else if (m_rearCount == 4)
        m_rearOffset = (m_wheels[0].m_horizontalPos[2] + m_wheels[2].m_horizontalPos[2]) * -0.5f;
    m_track = fast_fabs(m_steeringWheels[0].m_horizontalPos[0] - m_steeringWheels[1].m_horizontalPos[0]);
    m_wheelbase = fast_fabs(m_steeringWheels[0].m_horizontalPos[2] - m_wheels[0].m_horizontalPos[2]);
}

void CUnderCarriageCar::UpdateWheelsYPos()
{
    float point[3];
    for (int i = 0; i < m_frontCount; ++i)
    {
        m_front[i].GetLowerPos(point);
        GetLocalPoint(point);
        m_steeringWheels[i].SetYPos(point[1]);
    }
    for (int j = 0; j < m_rearCount; ++j)
    {
        m_rear[j].GetLowerPos(point);
        GetLocalPoint(point);
        m_wheels[j].SetYPos(point[1]);
    }
}

void CUnderCarriageCar::RevolveWheels()
{
    float offset = m_track * m_turnRate * 0.5f;
    float left = m_speed * m_direction + offset;
    float right = m_speed * m_direction - offset;
    for (int i = 0; i < m_frontCount; i += 2)
    {
        m_steeringWheels[i].Revolve(m_speed * m_direction, m_acceleration);
        m_steeringWheels[i + 1].Revolve(m_speed * m_direction, m_acceleration);
        m_steeringWheels[i].SetNextTurnAngle(m_direction * m_steering);
        m_steeringWheels[i + 1].SetNextTurnAngle(m_direction * m_steering);
    }
    for (int j = 0; j < m_rearCount; j += 2)
    {
        m_wheels[j].Revolve(left, m_acceleration);
        m_wheels[j + 1].Revolve(right, m_acceleration);
    }
}

void CUnderCarriageCar::DynamicsFrameUpdate()
{
    float elapsed = (g_pSysInterface->m_frameTime.secs - m_lastUpdate.secs) *
                    (1.0f / 1024.0f);
    // The frame loop overrides the initial preset and caps catch-up at ten steps.
    m_timeStep = 0.005f;
    int steps = (int)(elapsed * 200.0f);
    if (steps >= 10)
        steps = 10;
    if (steps > 0)
    {
        for (int i = 0; i < steps; ++i)
            DynamicsTimeStep();
        if (steps >= 10)
            m_lastUpdate = g_pSysInterface->m_frameTime;
        else
            m_lastUpdate.secs += TIMETYPE::FromSeconds(steps * m_timeStep).secs;
    }
    UpdateYPos();
    CalcRollAndTilt();
    GetMat(m_mat, m_dir, m_roll, m_tilt);
}

void CUnderCarriageCar::SetGroundForDampers()
{
    // The indices advance even though this build probes every wheel.
    m_nextFront = (m_nextFront + 1) % m_frontCount;
    m_nextRear = (m_nextRear + 1) % m_rearCount;
    for (int i = 0; i < m_frontCount; ++i)
        m_front[i].SetGroundAndHorSpeed(m_speed, true, m_probeHeight);
    for (int j = 0; j < m_rearCount; ++j)
        m_rear[j].SetGroundAndHorSpeed(m_speed, true, m_probeHeight);
}

void CUnderCarriageCar::DynamicsTimeStep()
{
    DampersDynamicsTimeStep();
}

void CUnderCarriageCar::DampersDynamicsTimeStep()
{
    m_compression = 0.0f;
    for (int i = 0; i < m_frontCount; ++i)
    {
        m_front[i].DynamicsTimeStep(m_timeStep);
        if (m_front[i].m_compressed)
            m_compression = 1.0f;
    }
    for (int j = 0; j < m_rearCount; ++j)
    {
        m_rear[j].DynamicsTimeStep(m_timeStep);
        if (m_rear[j].m_compressed)
            m_compression = 1.0f;
    }
}

void CUnderCarriageCar::CorrectReversedDampers()
{
    float point[3];
    for (int i = 0; i < m_frontCount; ++i)
    {
        if (m_front[i].m_upper.m_pos - m_front[i].m_lower.m_pos < 0.0f)
        {
            vcpy(point, m_steeringWheels[i].m_horizontalPos);
            GetRootPoint(point);
            m_front[i].Init(point);
        }
    }
    for (int j = 0; j < m_rearCount; ++j)
    {
        if (m_rear[j].m_upper.m_pos - m_rear[j].m_lower.m_pos < 0.0f)
        {
            vcpy(point, m_wheels[j].m_horizontalPos);
            GetRootPoint(point);
            m_rear[j].Init(point);
        }
    }
}

void CUnderCarriageCar::SetGlobalHorizontalDamperPositions()
{
    float point[3];
    for (int i = 0; i < m_frontCount; ++i)
    {
        vcpy(point, m_steeringWheels[i].m_horizontalPos);
        m_body->GetRootPoint(point);
        m_front[i].SetHorizontalPos(point);
    }
    for (int j = 0; j < m_rearCount; ++j)
    {
        vcpy(point, m_wheels[j].m_horizontalPos);
        m_body->GetRootPoint(point);
        m_rear[j].SetHorizontalPos(point);
    }
}

void CUnderCarriageCar::UpdateYPos()
{
    m_pos[1] = 0.0f;
    for (int i = 0; i < m_frontCount; ++i)
        m_pos[1] += m_front[i].GetUpperYPos();
    for (int j = 0; j < m_rearCount; ++j)
        m_pos[1] += m_rear[j].GetUpperYPos();
    m_pos[1] /= m_frontCount + m_rearCount;
}

inline void CUnderCarriageCar::AdjustDamperPositions()
{
    float point[3];
    for (int i = 0; i < m_frontCount; ++i)
    {
        vcpy(point, m_steeringWheels[i].m_horizontalPos);
        GetRootPoint(point);
        m_front[i].AdjustYPos(point[1]);
    }
    for (int j = 0; j < m_rearCount; ++j)
    {
        vcpy(point, m_wheels[j].m_horizontalPos);
        GetRootPoint(point);
        m_rear[j].AdjustYPos(point[1]);
    }
}

void CUnderCarriageCar::UpdateAccelAndTurn()
{
    float front = 0.0f, rear = 0.0f;
    if (m_speed > 1.0f / 8192.0f)
    {
        if (m_direction * m_acceleration < 0.0f)
        {
            front = fast_fabs(m_acceleration) / m_accelScale;
        }
        else if (m_direction * m_acceleration > 0.0f)
        {
            rear = fast_fabs(m_acceleration) / m_accelScale;
        }
    }
    if (front > 20.0f)
        front = 20.0f;
    if (rear > 20.0f)
        rear = 20.0f;
    for (int i = 0; i < m_frontCount; ++i)
        m_front[i].m_gravityScale = front + 1.0f;
    for (int j = 0; j < m_rearCount; ++j)
        m_rear[j].m_gravityScale = rear + 1.0f;
    int side = 0;
    if (m_direction * m_turnRate <= 0.0f)
        side = 1;
    float turn = fast_fabs(m_turnRate) / m_turnScale;
    if (turn < 0.0f)
        turn = 0.0f;
    else if (turn > 3.0f)
        turn = 3.0f;
    for (int a = 0; a < m_frontCount; a += 2)
        m_front[a + side].m_gravityScale += turn;
    for (int b = 0; b < m_rearCount; b += 2)
        m_rear[b + side].m_gravityScale += turn;
}

void CUnderCarriageCar::CalcRollAndTilt()
{
    float roll = 0.0f;
    for (int i = 0; i < m_frontCount; i += 2)
    {
        if (fast_fabs(m_front[i + 1].GetUpperYPos() - m_front[i].GetUpperYPos()) > fast_fabs(roll))
            roll = m_front[i + 1].GetUpperYPos() - m_front[i].GetUpperYPos();
    }
    for (int j = 0; j < m_rearCount; j += 2)
    {
        if (fast_fabs(m_rear[j + 1].GetUpperYPos() - m_rear[j].GetUpperYPos()) > fast_fabs(roll))
            roll = m_rear[j + 1].GetUpperYPos() - m_rear[j].GetUpperYPos();
    }
    float tilt = m_rear[0].GetUpperYPos() - m_front[0].GetUpperYPos();
    if (fast_fabs(m_rear[1].GetUpperYPos() - m_front[1].GetUpperYPos()) > fast_fabs(tilt))
        tilt = m_rear[1].GetUpperYPos() - m_front[1].GetUpperYPos();
#pragma inline_depth(0)
    m_targetRoll = RenderAtan(roll / m_track);
    m_targetTilt = RenderAtan(tilt / m_wheelbase);
#pragma inline_depth()
    REH2_LIMIT_VEHICLE_ANGLE(m_targetRoll);
    REH2_LIMIT_VEHICLE_ANGLE(m_targetTilt);
    PullVehicleAngle(m_roll, m_targetRoll);
    PullVehicleAngle(m_tilt, m_targetTilt);
}

void CUnderCarriageCar::GetMat(float (&matrix)[9], float (&direction)[3], float roll, float tilt)
{
    BuildVehicleMatrix(matrix, direction, roll, tilt);
}

inline void CUnderCarriageCar::DebugShow(int color)
{
    static unsigned int lBox = 0;
    float size[3];
    m_body->m_pBaseGeom->GetSize(size);
    if (!lBox)
        lBox = g_pSysInterface->m_engine->m_pRoot->AddBox(m_mat, m_pos, size, 0xff, false);
    else
        g_pSysInterface->m_engine->m_pRoot->ModifyBox(lBox, m_mat, m_pos, size, 0xff, false);
    for (int i = 0; i < m_frontCount; ++i)
        m_front[i].DebugShowDamper(color);
    for (int j = 0; j < m_rearCount; ++j)
        m_rear[j].DebugShowDamper(color);
}

#include "engine/zstdlib/trigonometry_atan.inl"
