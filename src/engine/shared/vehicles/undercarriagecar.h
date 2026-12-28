#ifndef REH2_UNDERCARRIAGECAR_H
#define REH2_UNDERCARRIAGECAR_H

#include "engine/timetype.h"
#include "engine/shared/dynamics1d/damper.h"
#include "engine/shared/vehicles/wheel.h"

// The PC dispatch uses values 0 through 3 in this order. Enumerator and
// field names describe the observed calls and arithmetic.
enum ECarType
{
    LightCar,
    HeavyCar,
    VeryHeavyCar,
    LargeTruck
};

#pragma pack(push, 1)
class CUnderCarriageCar
{
public:
    CUnderCarriageCar();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2();
    void Init(ZGROUP* body, ECarType type, float length);
    void SetParamsLightCar(float length);
    void SetParamsHeavyCar(float length);
    void SetParamsVeryHeavyCar(float length);
    void SetParamsLargeTruck(float length);
    void InitPosDir(const float* pos, const float* dir);
    void InitGlobalDamperPositions();
    void FrameUpdate(float* matrix, float* position, const float* pos, const float* dir,
                     float speed, float acceleration, float steering, float direction);
    void GetMatPos(float (&matrix)[9], float (&position)[3]);
    void GetRootPoint(float (&point)[3]);
    void GetLocalPoint(float (&point)[3]);
    void InitWheels();
    void UpdateWheelsYPos();
    void RevolveWheels();
    void DynamicsFrameUpdate();
    void SetGroundForDampers();
    void DynamicsTimeStep();
    void DampersDynamicsTimeStep();
    void CorrectReversedDampers();
    void SetGlobalHorizontalDamperPositions();
    void UpdateYPos();
    void AdjustDamperPositions();
    void UpdateAccelAndTurn();
    void CalcRollAndTilt();
    void GetMat(float (&matrix)[9], float (&direction)[3], float roll, float tilt);
    void DebugShow(int color);

    float GetFrontOffset() const { return m_frontOffset; }
    float GetRearOffset() const { return m_rearOffset; }

    float m_pos[3];
    float m_mat[9];
    float m_tilt;
    float m_targetTilt;
    float m_roll;
    float m_targetRoll;
    int m_nextFront;
    int m_nextRear;
    TIMETYPE m_lastUpdate;
    float m_dir[3];
    float m_previousDir[3];
    float m_probeHeight;
    float m_speed;
    float m_acceleration;
    float m_turn;
    float m_turnRate;
    float m_steering;
    float m_direction;
    float m_compression;
    ZGROUP* m_body;
    int m_frontCount;
    int m_rearCount;
    float m_accelScale;
    float m_turnScale;
    float m_timeStep;
    float m_frontOffset;
    float m_rearOffset;
    float m_track;
    float m_wheelbase;
    CDamper m_front[4];
    CDamper m_rear[4];
    CSteeringWheel m_steeringWheels[4];
    CWheel m_wheels[4];
};
#pragma pack(pop)

#endif
