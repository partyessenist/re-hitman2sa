#ifndef REH2_PARTICLE1D_H
#define REH2_PARTICLE1D_H

class ZLoadGame;
class ZSaveGame;

#pragma pack(push, 1)
class CParticle1D
{
public:
    CParticle1D();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2();
    void SetParamsLightCar();
    void SetParamsHeavyCar();
    void SetParamsVeryHeavyCar();
    void SetParamsLargeTruck();
    void SetParamsTank();
    void InitPos(float pos);
    void InitGroundPos(float pos);
    void SetGroundAndHorSpeed(float ground, float speed);
    void SetHorSpeed(float speed);
    void Euler(float dt);
    void EulerG(float dt);
    float DetectBump();
    bool AtMinPos();
    void SetPos(float pos);
    void SetSpd(float speed);
    void SetMass(float mass);
    float GetMass();
    float GetGroundPos();

    float m_pos;
    float m_speed;
    float m_force;
    float m_groundPos;
    float m_lastBumpTime;
    float m_horSpeed;
    float m_groundDelta;
    float m_groundSpeed;
    float m_invMass;
    float m_bumpClearance;
    float m_parameterA;
    float m_parameterB;
    float m_bumpThreshold;
    float m_bumpDelay;

private:
    void Integrate(float dt)
    {
        m_speed += m_invMass * m_force * dt;
        m_pos += m_speed * dt;
    }
};
#pragma pack(pop)

#endif
