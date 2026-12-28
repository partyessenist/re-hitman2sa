#ifndef REH2_WHEEL_H
#define REH2_WHEEL_H

class ZGROUP;
class ZBaseGeom;
class ZSaveGame;
class ZLoadGame;

#pragma pack(push, 1)
class CWheel
{
public:
    // The state names are descriptive. Save and Load use one four-byte field.
    enum RevolveState
    {
        Rolling,
        Spinning,
        Locked
    };

    CWheel();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2();
    void SetParamsLightCar();
    void SetParamsHeavyCar();
    void SetParamsVeryHeavyCar();
    void SetParamsLargeTruck();
    void SetParamsTank();
    virtual void Init(const ZGROUP* parent, ZBaseGeom* geom, bool driven);
    void Revolve(float speed, float acceleration);
    RevolveState GetRevolveState();
    void SetYPos(float y);

    float m_pos[3];
    RevolveState m_state;
    float m_radius;
    ZBaseGeom* m_geom;
    float m_horizontalPos[3];
    bool m_driven;
    float m_spinAccel;
    float m_lockAccel;
    float m_yOffset;
};

class CSteeringWheel
{
public:
    CSteeringWheel();
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void Load2();
    void SetParamsLightCar();
    void SetParamsHeavyCar();
    void SetParamsVeryHeavyCar();
    void SetParamsLargeTruck();
    virtual void Init(const ZGROUP* parent, ZGROUP* group, bool driven);
    void Revolve(float speed, float acceleration);
    CWheel::RevolveState GetRevolveState();
    void SetYPos(float y);
    void SetTurnAngle(float angle);
    void SetNextTurnAngle(float angle);

    float m_pos[3];
    float m_angle;
    float m_target;
    ZGROUP* m_group;
    float m_horizontalPos[3];
    CWheel m_wheel;
};
#pragma pack(pop)

#endif
