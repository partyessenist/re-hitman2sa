#ifndef REH2_DAMPER_H
#define REH2_DAMPER_H

#include "engine/shared/dynamics1d/particle1d.h"
#include "engine/shared/dynamics1d/spring1d.h"
#include "engine/shared/savecoli.h"

class REFTAB;

#pragma pack(push, 1)
class CDamper
{
public:
    CDamper();
    ~CDamper();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2();
    void SetParamsLightCar(float length);
    void SetParamsHeavyCar(float length);
    void SetParamsVeryHeavyCar(float length);
    void SetParamsLargeTruck(float length);
    void SetParamsTank(float length);
    void Init(const float* pos);
    void InitAtGround(const float* pos);
    void SetHorizontalPos(const float* pos);
    void AdjustPos(const float* pos);
    void AdjustYPos(float y);
    void SetGroundAndHorSpeed(float speed, bool update, float y);
    void DynamicsTimeStep(float dt);
    void SatisfyConstraints();
    float GetLowerYPos();
    float GetUpperYPos();
    void GetLowerPos(float (&pos)[3]);
    void GetUpperPos(float (&pos)[3]);
    float FindGround(float y);
    void DebugShowDamper(int color);
    void DeleteDebugGeom();

    float m_pos[3];
    float m_gravityScale;
    bool m_compressed;
    float m_gravity;
    float m_minLength;
    float m_maxLength;
    float m_compressionThreshold;
    CSpring1D m_spring;
    CParticle1D m_lower;
    CParticle1D m_upper;
    CSaveColi m_collision;
    REFTAB* m_lines;
    REFTAB* m_boxes;
};
#pragma pack(pop)

#endif
