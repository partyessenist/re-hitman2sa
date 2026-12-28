#ifndef REH2_SPRING1D_H
#define REH2_SPRING1D_H

class ZLoadGame;
class ZSaveGame;
class CParticle1D;

#pragma pack(push, 1)
class CSpring1D
{
public:
    CSpring1D();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2(CParticle1D* first, CParticle1D* second);
    void SetParamsLightCar(float length);
    void SetParamsHeavyCar(float length);
    void SetParamsVeryHeavyCar(float length);
    void SetParamsLargeTruck(float length);
    void SetParamsTank(float length);
    void DoBump(float factor);
    float ApplyForce(float dt);
    void Reset();
    void SetSuperDamped(float period, float mass, float length, float factor);
    void SetParams(float stiffness, float damping, float length);
    void SetParams(float stiffness, float damping, float length, CParticle1D* first, CParticle1D* second);
    void SetRestLen(float length);
    float GetLen();
    void SetParticles(CParticle1D* first, CParticle1D* second);

    float m_length;
    float m_previousLength;
    float m_speed;
    float m_bumpTime;
    float m_stiffness;
    float m_damping;
    float m_restLength;
    float m_parameter;
    float m_fBumpFac;
    CParticle1D* m_first;
    CParticle1D* m_second;
};
#pragma pack(pop)

#endif
