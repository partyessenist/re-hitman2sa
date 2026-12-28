#ifndef REH2_ZMOVEMENT_H
#define REH2_ZMOVEMENT_H

#include "engine/timetype.h"

class ZGEOM;
class ZSHAPE;
class ZLIST;
class ZPlayer;
class ZCollisionBox;
class ZSaveGame;
class ZLoadGame;
struct ZSphereImpact;
struct AnimHeader;

struct ZAnimDefs
{
    AnimHeader* anim;
    float speed;
    int frames;
    float cycleDist[3];
};

// The enumerator spellings are provisional.
enum ZMOVEMENTS
{
    MOVEMENT_ANIMATION = 1,
    MOVEMENT_STAND = 2,
    MOVEMENT_BASEMOVE = 3,
    MOVEMENT_ACTION = 4,
    MOVEMENT_GUIDE = 5,
    MOVEMENT_FALL = 8,
    MOVEMENT_GUIDETOMATPOS = 9,
    MOVEMENT_DIALOG = 10
};

// Inferred ZPlayer status masks. The controls' input bits use a
// separate encoding, translated by ControlBodyStrafeBase.
enum PlayerMovementFlags
{
    MoveWalk = 1,
    MoveRun = 2,
    MoveBackward = 4,
    MoveStrafeLeft = 8,
    MoveStrafeRight = 0x10,
    MoveTurnLeft = 0x20,
    MoveTurnRight = 0x40,
    MoveStopRun = 0x80,
    MoveIdle = 0x100,
    MoveControlsDisabled = 0x200,
    MoveSneak = 0x400,
    MoveDragBody = 0x800,
    MoveCarryBody = 0x1000,
    MoveLeanLeft = 0x2000,
    MoveLeanRight = 0x4000,
    MoveReverseLean = 0x8000,
    MoveLeanShoot = 0x10000,
    MoveKillAction = 0x20000,
    MoveDead = 0x40000,
    MoveStairsUp = 0x80000,
    MoveStairsDown = 0x100000,
    MoveAction = 0x800000,
    MoveHoldingWeapon = 0x1000000,

    MoveWalkOrRun = MoveWalk | MoveRun,
    MoveStrafe = MoveStrafeLeft | MoveStrafeRight,
    MoveTravel = MoveWalkOrRun | MoveStrafe,
    MoveDragOrCarry = MoveDragBody | MoveCarryBody,
    MoveLean = MoveLeanLeft | MoveLeanRight,
    MoveTurn = MoveTurnLeft | MoveTurnRight,
    MoveStanding = MoveIdle | MoveTurn | MoveLean,
    MoveDirections = MoveTravel | MoveBackward | MoveTurn | MoveLean | MoveReverseLean,
    MoveBodyInput = MoveDirections | MoveSneak | MoveLeanShoot,
    MoveBodyControl = MoveBodyInput | MoveStopRun | MoveIdle,
    MoveStairs = MoveStairsUp | MoveStairsDown
};

#pragma pack(push, 1)
// SLUS names ANIMTYPE. Directional names follow GetAnims and the
// movement flag tests. Random lists reuse the same slots by index.
enum ANIMTYPE
{
    ANIMTYPE_FORWARD, ANIMTYPE_BACKWARD, ANIMTYPE_LEFT, ANIMTYPE_RIGHT,
    ANIMTYPE_FORWARD_LEFT, ANIMTYPE_FORWARD_RIGHT, ANIMTYPE_BACKWARD_LEFT, ANIMTYPE_BACKWARD_RIGHT,
    ANIMTYPE_STAIRS_UP, ANIMTYPE_STAIRS_DOWN, ANIMTYPE_BACKWARD_STAIRS_UP, ANIMTYPE_BACKWARD_STAIRS_DOWN
};

class ZAnimDefsList
{
public:
    ZAnimDefsList();
    virtual void Add(ZAnimDefs* defs, ANIMTYPE type, float weight);
    virtual ZAnimDefs* GetAnim(ANIMTYPE type);
    virtual void Save(ZSaveGame* game);
    virtual void Load(ZLoadGame* game);
    void UpdateEnd();
    float GetFramePrc(float frame);

protected:
    ZAnimDefs* Current() const
    {
        return m_index < 0 ? 0 : m_entries[m_index].defs;
    }

    struct Entry
    {
        float weight;
        ZAnimDefs* defs;
    };

    int m_index;
    float m_weight;
    TIMETYPE m_last;
    TIMETYPE m_end;
    Entry m_entries[12];
};

class ZAnimDefsListRandom : public ZAnimDefsList
{
public:
    ZAnimDefsListRandom();
    virtual void Add(ZAnimDefs* defs, ANIMTYPE type, float weight);
    virtual ZAnimDefs* GetAnim(float frame);

private:
    unsigned int m_count;
};

class ZMovementBase
{
public:
    ZMovementBase(ZPlayer* player, unsigned int id);
    virtual void ClassInit2();
    virtual ~ZMovementBase();
    virtual bool TerminateControl();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void GotControl() {}
    virtual void RemoveControl() {}
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void AnimEnd();
    virtual void GetAnims();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual bool DisableUpperBody() { return false; }
    virtual bool DisableHeadDirection() { return false; }
    virtual float BlendInSpeed(AnimHeader* anim);
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void CalcNewSpeed(const float*, const float*, float*, float*);
    virtual void CalcNewPosAndSpeed(const float*, const float*, float*, float*, float*);
    virtual void CheckGroundContact(float, float);
    virtual bool CheckCollision(const float*, const float*, float*, float*, float*) const;
    virtual bool CheckMovingSphereCollision(ZSphereImpact*, const float*, float*, float*) const;
    virtual bool GetActiveAnimMovement(const float*, const float*, float*, float*) const;
    virtual void GetSettingsFromAnim(ZAnimDefs* defs) const;
    virtual AnimHeader* FindBestAnim(const char* name) const;
    virtual bool ChangeDimensions(float*, float*, const float*, const float*) const;

    void OverrideFrameTime(TIMETYPE time, float delta);
    TIMETYPE FrameTime() const;
    float DeltaTime() const;

    ZPlayer* m_player;
    ZCollisionBox* m_collision;
    float m_animTime;
    unsigned int m_id;
    TIMETYPE m_frameTime;
    float m_deltaTime;
};

class ZMovementBaseMove : public ZMovementBase
{
public:
    ZMovementBaseMove(ZPlayer* player, unsigned int id);
    virtual ~ZMovementBaseMove();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void CalcNewSpeed(const float*, const float*, float*, float*);
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual void GetAnims();
    virtual ZAnimDefsList* GetActiveWalkDefsList();

    ZAnimDefs* m_current;
    ZAnimDefsList m_walk;
    ZAnimDefsList m_sneak;
    ZAnimDefsList m_drag;
    ZAnimDefs m_runDefs[7];
    ZAnimDefs m_walkDefs[6];
    ZAnimDefs m_turnDefs[2];
    ZAnimDefs m_leanDefs[4];
    ZAnimDefs m_leanShootDefs[2];
    unsigned char m_unknown_0374[0x18];
    ZAnimDefs m_sneakDefs[4];
    ZAnimDefs m_dragDefs[4];
};

class ZMovementStand : public ZMovementBase
{
public:
    ZMovementStand(ZPlayer* player, unsigned int id);
    virtual ~ZMovementStand();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual float BlendInSpeed(AnimHeader*);
    virtual void GetAnims();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);

    ZAnimDefs m_stand[8];
    ZAnimDefsListRandom m_idle;
    ZAnimDefsListRandom m_drag;
    ZAnimDefsListRandom m_sneak;
};

class ZMovementGuide : public ZMovementBaseMove
{
public:
    ZMovementGuide(ZPlayer* player, unsigned int id);

    virtual ~ZMovementGuide();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void ClassInit2();
    virtual void GotControl();
    virtual void RemoveControl();
    virtual bool TerminateControl();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void CalcNewSpeed(const float*, const float*, float*, float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    void RunGuide(const float*, float*, float*, float*);
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual void GetAnims();
    virtual bool DisableUpperBody();
    virtual bool DisableHeadDirection() { return true; }

    float m_splineTime;
    ZSHAPE* m_guide;
    ZLIST* m_guideList;
    float m_ladderTop[3];
    float m_guideOffset[3];
    AnimHeader* m_climbLadder;
    float m_ladderPhase;
    bool m_onLadder;
    // Guide entry and exit latches inferred from WantControl,
    // CalcNewSpeed and RunGuide.
    bool m_turnFromLadder;
    float m_guideDirection[3];
    bool m_strafeLeft;
    bool m_strafeRight;
    bool m_suppressLadderLook;
    bool m_reverseGuide;
};

class ZMovementAction : public ZMovementBase
{
public:
    ZMovementAction(ZPlayer* player, unsigned int id);

    virtual ~ZMovementAction();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual void AnimEnd();
    virtual void GetAnims();
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);

    AnimHeader* m_climbOn;
    bool m_active;
};

class ZMovementAnimation : public ZMovementBase
{
public:
    ZMovementAnimation(ZPlayer* player, unsigned int id);
    virtual ~ZMovementAnimation();
    virtual bool WantControl(const float*, const float*, const float*);
    virtual void Move(const float*, const float*, float*, float*, float*);
    virtual float GetActiveAnim(AnimHeader**, const float*, const float*, const float*, const float*);
    virtual bool DisableHeadDirection() { return true; }
};
#pragma pack(pop)

inline bool ZMovementGuide::DisableUpperBody()
{
    return true;
}

#endif
