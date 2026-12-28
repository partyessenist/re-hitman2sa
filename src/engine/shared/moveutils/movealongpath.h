#ifndef REH2_MOVEALONGPATH_H
#define REH2_MOVEALONGPATH_H

// Nine local copies survive in movement units. Original header and purpose unknown.
static float mdb = 1.0f;

class ZSHAPE;
class ZSaveGame;
class ZLoadGame;

// Windows uses packed flags. PS2 uses four-byte fields at those locations.
#pragma pack(push, 1)
class CMoveAlongPath
{
public:
    CMoveAlongPath();
    bool Save(ZSaveGame*);
    bool Load(ZLoadGame*);
    void Load2();
    bool Initialized() const;
    void FrameUpdate();
    void InitSplineVal(float);
    void SetPath(ZSHAPE*, float);
    void ChangePath(ZSHAPE*, float);
    void SetPath(unsigned int, float);
    void SetNextPath(unsigned int, float);
    float GetClosestPoint(float, const float*, float);
    virtual void MoveToSplineVal(float, bool);
    float FindSplineVal(const float*, float);
    float FindSplineVal(unsigned int, float);
    virtual float OffsetSplineVal(float);
    void AddDistance(float);
    void TempStop(float);
    void Continue();
    virtual void SetTargetSpeed(float, float);
    void GetDirToSplineVal(float (&dir)[3], float);
    void GetPosDir(float (&pos)[3], float (&dir)[3], float);
    void SetMoveParams(float, float, float);
    float CalcTurnAngle(float, float);
    virtual float GetSplineVal() const { return value; }
    virtual float PathLength() const { return length; }
    virtual float DirFactor() const { return direction; }
    virtual float DistToDest() const { return distance; }
    virtual ZSHAPE* GetPath() { return m_pPath; }
    virtual void SetSplineVal(float);
    void UpdateDistToDest();
    void CheckForStop();
    float CalcDistance(float, float);
    virtual float CalcAcceleration(float, float);
    void UpdateSpeed();
    void UpdatePosition();
    void UpdateTurnState();
    bool TurnAhead();
    bool Turning();
    void DebugDraw(float);

    const float* GetPosition() const { return position; }
    const float* GetDirection() const { return tangent; }
    bool IsInTurn() const { return turnState == InTurn; }
    bool IsIdle() const { return moveState == Idle; }
    float GetAcceleration() const { return acceleration; }
    float GetTurnAngle() const { return turnAngle; }
    float GetSpeed() const { return speed; }
    float GetCruiseSpeed() const { return cruiseSpeed; }
    float GetStartAccel() const { return startAccel; }
    float GetStopAccel() const { return stopAccel; }
    bool IsBraking() const { return moveState == Braking; }
    bool IsApproachingTurn() const { return turnState == Approaching; }
    bool IsLeavingTurn() const { return turnState == Leaving; }

private:
    enum TurnState { Straight, Approaching, Entering, InTurn, Leaving };
    enum MoveState { Idle, Moving, Braking, ChangingPath };

    float value;
    float position[3];
    float tangent[3];
    float direction;
    float speed;
    float acceleration;
    float targetSpeed;
    float distance;
    bool arrived;
    float turnAngle;
    TurnState turnState;
    MoveState moveState;
    float frameTime;
    float nextValue;
    bool stopAtDest;
    float destination;
    bool paused;
    // The earlier Windows diagnostics name both paths at line 181
    // and identify the second one again at line 346.
    ZSHAPE* m_pPath;
    ZSHAPE* m_pNextPath;
    float length;
    float cruiseSpeed;
    float startAccel;
    float stopAccel;
    float lookAhead;
};
#pragma pack(pop)

#endif
