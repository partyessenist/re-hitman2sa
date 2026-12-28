#ifndef REH2_ZHITMAN2MOVEMENTS_H
#define REH2_ZHITMAN2MOVEMENTS_H

#include "engine/geomsextend/zmovement.h"

class ZHITMAN2;

#pragma pack(push, 1)

class ZHM2MovementBaseMove : public ZMovementBaseMove
{
public:
    ZHM2MovementBaseMove(ZHITMAN2* player, ZMOVEMENTS id);

    virtual ~ZHM2MovementBaseMove();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool WantControl(const float*, const float*, const float*);
    virtual bool ChangeDimensions(float*, float*, const float*, const float*) const;
    virtual void CalcNewSpeed(const float*, const float*, float*, float*);
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual AnimHeader* GetAmbientAnim(float*);
    virtual ZAnimDefsList* GetActiveWalkDefsList();
    virtual void GetAnims();

    ZHITMAN2* Owner() const { return m_owner; }
    static inline bool PrepareDimensions(ZHITMAN2* const&, int, unsigned int, float*, const float*);
    static inline void ApplyDimensions(ZHITMAN2* const&, bool, int, unsigned int);

    ZHITMAN2* m_owner;
    ZAnimDefs m_sneakTurns[2];
    ZAnimDefs m_sneakDiagonals[4];
    ZAnimDefsList m_crouch;
    ZAnimDefs m_crouchDefs[10];
    ZAnimDefs m_runStrafe[2];
    ZAnimDefs m_runStop;
    ZAnimDefs m_walkDiagonals[4];
    ZAnimDefs m_runBack[2];
    ZAnimDefs m_dragDiagonals[4];
    ZAnimDefs m_dragTurns[2];
    ZAnimDefs m_ambient[4];
    unsigned char m_unknown_080c[4];
};

class ZHM2MovementStand : public ZMovementStand
{
public:
    ZHM2MovementStand(ZHITMAN2* player, ZMOVEMENTS id);

    virtual ~ZHM2MovementStand();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void GetAnims();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual void CalcNewSpeed(const float*, const float*, float*, float*);
    virtual bool ChangeDimensions(float*, float*, const float*, const float*) const;
    virtual int GetLeanActive();

private:
    inline float LoopLean(const ZAnimDefs&, float, float);
    inline int LeanFrameTicks(const TIMETYPE&, const ZAnimDefs&) const;
    bool CheckLean(const float*, const float*, const float*);

    ZHITMAN2* m_owner;
    ZAnimDefs m_crawl[2];
    ZAnimDefs m_crouch;
    // Slot names inferred from the four GetAnims requests.
    enum { LeanLeft, LeanRight, LeanShootLeft, LeanShootRight, LeanCount };
    ZAnimDefs m_lean[LeanCount];
    ZAnimDefsListRandom m_standList;
    bool m_blocked;
    unsigned char m_unknown_0369;
    bool m_returnLeft;
    bool m_returnRight;
    unsigned char m_unknown_036c[8];
    float m_distance;
};

class ZHM2MovementAction : public ZMovementAction
{
public:
    ZHM2MovementAction(ZHITMAN2* player, ZMOVEMENTS id);

    virtual ~ZHM2MovementAction();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void AnimEnd();
    virtual void GetAnims();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);

private:
    void SendActorListMessage(unsigned short);
    void ExecuteWindowAction(const float*, const float*, const float*, ZGEOM*);
    void ExecuteWallAction(const float*, const float*, const float*, ZGEOM*);
    void CheckAnimationFrameNumber();
    inline void StartClimb(const float* matrix, const float* position,
                           const float* facing, const float* destination, bool window);

    ZHITMAN2* m_owner;
    ZAnimDefs m_window;
    ZAnimDefs m_wall;
    bool m_sent;
    float m_position[3];
    float m_matrix[9];
    bool m_checkCollision;
    float m_endFrame;
    TIMETYPE m_start;
};

class ZHM2MovementGuide : public ZMovementGuide
{
    friend class ZHITMAN2;
public:
    ZHM2MovementGuide(ZHITMAN2* player, unsigned int id);

    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual bool WantControl(const float*, const float*, const float*);
    virtual bool DisableUpperBody();
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void GotControl();
    virtual void RemoveControl();
    ZHITMAN2* Owner() const { return m_owner; }
    virtual void GetAnims();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);

private:
    void MoveInTruck(const float*, const float*, float*, float*, float*);
    void RunGuideInTruck(const float*, float*, float*, float*);
    void CalcNewSpeedInTruck(const float*, const float*, float*, float*);

    ZHITMAN2* m_owner;
    bool m_active;
    bool m_inTruck;
    int m_truckRef;
    AnimHeader* m_climbTruck;
    bool m_skipNextControl;
    bool m_passedTruckThreshold;
    bool m_truckExitEnabled;
};

class ZHM2MovementAnimation : public ZMovementAnimation
{
public:
    ZHM2MovementAnimation(ZHITMAN2* player, unsigned int id);
    virtual ~ZHM2MovementAnimation();
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void AnimEnd();

private:
    ZHITMAN2* m_owner;
};

class ZHM2MovementJump : public ZHM2MovementBaseMove
{
public:
    ZHM2MovementJump(ZHITMAN2* player, unsigned int id);
    virtual ~ZHM2MovementJump();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void GotControl();
    virtual bool TerminateControl();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void GetAnims();

private:
    bool m_active;
    TIMETYPE m_start;
    float m_height;
    bool m_takeoff;
    float m_land;
    bool m_landed;
    ZAnimDefs m_jump;
    TIMETYPE m_retry;
};

class ZHM2MovementGuideToMatPos : public ZMovementBase
{
    friend class ZHITMAN2;
public:
    ZHM2MovementGuideToMatPos(ZHITMAN2* player, unsigned int id);

    virtual ~ZHM2MovementGuideToMatPos();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void AnimEnd();
    void GuideToMatPos(float*, float*, AnimHeader*, bool*, float);

private:
    ZHITMAN2* m_owner;
    bool m_active;
    AnimHeader* m_anim;
    bool m_checkCollision;
    float m_matrix[9];
    float m_position[3];
    unsigned char m_unknown_0056[4];
    bool* m_completed;
};

class ZHM2MovementFall : public ZHM2MovementBaseMove
{
public:
    ZHM2MovementFall(ZHITMAN2* player, unsigned int id);

    virtual ~ZHM2MovementFall();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void GotControl();
    virtual bool TerminateControl();
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void GetAnims();
    virtual void CalcNewSpeed(const float*, const float*, float*, float*);
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);

private:
    AnimHeader* m_fallingAnim;
    AnimHeader* m_hardLand;
    AnimHeader* m_softLand;
    float m_safeHeight;
    float m_highFall;
    float m_damageScale;
    bool m_active;
    bool m_falling;
    bool m_landed;
    float m_peak;
    TIMETYPE m_start;
    TIMETYPE m_land;
    int m_landing;
    float m_speed[3];
};

class ZHM2MovementDialog : public ZMovementStand
{
public:
    ZHM2MovementDialog(ZHITMAN2* player, unsigned int id);

    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);

    ZHITMAN2* m_owner;
    float m_facing[3];
};
#pragma pack(pop)

#endif
