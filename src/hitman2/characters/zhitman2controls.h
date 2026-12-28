#ifndef REH2_ZHITMAN2CONTROLS_H
#define REH2_ZHITMAN2CONTROLS_H

class ZLoadGame;
class ZSaveGame;
class ZHITMAN2;

#pragma pack(push, 1)
class ZHitman2ControlsBase
{
public:
    ZHitman2ControlsBase(ZHITMAN2*);
    virtual void ControlBodyStrafeBase();
    virtual void ControlBodyTurnBase() = 0;
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void UpdateInput();
    virtual void ControlBody();
    virtual void SetTurnSpeedScale(float);
    virtual float GetTurnSpeedScale() const;
    bool IsLookAroundActive();

protected:
    inline void ApplyRelativeTurn(float speed);
    ZHITMAN2* m_owner;
    unsigned int m_flags;
    float m_strafe;
    float m_forward;
    float m_turnSpeedScale;
};

class ZHitman2ControlMouse : public ZHitman2ControlsBase
{
public:
    ZHitman2ControlMouse(ZHITMAN2*);
    virtual void ControlBody();
    virtual void ControlBodyTurnBase();
};

class ZHitman2ControlGamepadBase : public ZHitman2ControlsBase
{
public:
    ZHitman2ControlGamepadBase(ZHITMAN2*);
    virtual void UpdateInput();
    virtual void ControlBody();
    virtual void ControlBodyTurnBase();

private:
    bool m_flag;
};

// Provisional name for the Windows P5 glove controls.
class ZHitman2ControlP5 : public ZHitman2ControlsBase
{
public:
    ZHitman2ControlP5(ZHITMAN2*);
    virtual void ControlBodyTurnBase();
};
#pragma pack(pop)

inline void ZHitman2ControlsBase::SetTurnSpeedScale(float scale)
{
    m_turnSpeedScale = scale;
}

inline float ZHitman2ControlsBase::GetTurnSpeedScale() const
{
    return m_turnSpeedScale;
}

#endif
