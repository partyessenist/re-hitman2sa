#ifndef REH2_ZPLAYER_H
#define REH2_ZPLAYER_H

#include "engine/zstdlib/zbonecontrol.h"
#include "zlnkwhands.h"
#include "zmovement.h"
#include "engine/zstdlib/ztreftab.h"
#include "engine/drawing/zcollisionbox.h"

#pragma pack(push, 1)
class ZMoveNotify;
class CConsoleCommand;

class ZPlayer : public ZLNKWHANDS
{
    friend class ZMovementBase;
    friend class ZActor;
    friend class ZHITMAN2;
    friend class ZTRACKLNKHM2;
    friend class ZMovementAction;
    friend class ZMovementStand;
    friend class ZMovementBaseMove;
    friend class ZMovementGuide;
    friend class ZHM2MovementGuide;
    friend class ZHM2MovementBaseMove;
    friend class ZHM2MovementStand;
    friend class ZHM2MovementFall;
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x80200014 };

    static float m_fGodMode;
    static float m_fDisplayCollisionInfo;

    ZPlayer(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZPlayer();
    virtual void ClassFrameUpdate();
    virtual void OperateObject(CAction*) {}
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void ResetAllAnimBones();
    virtual void MoveToMatPos(const float* matrix, const float* position);
    virtual bool ShouldEmitFootDust() const;
    virtual void SetDialog(bool dialog);
    virtual void ForceLHandItem(ZItem* item, bool force);
    virtual void ForceRHandItem(ZItem* item, bool force);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void PushState();
    virtual void PopState();
    virtual void GetRootCenter(float* matrix, float* position) const;
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    bool UseMovementAnimation();
    ZMovementBase* SolveActiveMovement(const float* matrix, const float* position);
    void DebugControl();
    float CheckMoveObjectTorso(float* outPosition, float* outMatrix, ZBaseGeom* geom,
        const float* fromMatrix, const float* fromPosition, const float* toMatrix,
        const float* toPosition, const float* matrix, const float* position);
    void SetMainRoom();
    virtual void SetRootTM(const float* matrix, const float* position);
    virtual void ClassInit2();
    virtual void CalcAnimRemapNames();
    virtual void AnimEnd(const char* name, int flags);
    virtual bool IsRunning() const;
    virtual bool IsWalking() const;
    virtual bool IsStanding() const;
    virtual bool IsSneaking() const;
    virtual bool IsDead() const;
    virtual SREF PlayHMSound(char* name) const;
    virtual int GetSoundSet() const;
    virtual bool Die(bool);
    virtual void DisplayCollisionsBounds(bool enabled);
    virtual void DisableCollision();
    virtual void EnableCollision();
    virtual void DisableT1();
    virtual void EnableT1();
    virtual void DragBody(ZGEOM* body);
    virtual void CarryBody(ZGEOM* body);
    virtual void AddNearItem(unsigned int item);
    virtual void RemoveNearItem(unsigned int item);
    virtual void GetCenterMatPos(float* matrix, float* position) const;
    virtual void GetCenterSphere(float* matrix, float* position, float* size) const;
    virtual float GetLastFrameMovedDistance(float* distance);
    virtual void DisableControls();
    virtual void EnableControls();
    virtual void SetContactGeom(unsigned int geom);
    virtual bool GetGroundContact() const;
    virtual void SetGroundContact(bool contact);
    virtual bool IsMoveBlocked(AnimHeader*, const float*, const float*, const float*, const float*);
    virtual void WeaponShotFired() {}
    virtual unsigned int GetSuit();
    void PositionCollisionBox(ZCollisionBox* box, ZBaseGeom* geom, const float* start, const float* end);
    virtual void MoveCenterToMatPos(const float* matrix, const float* position);
    virtual const float* GetExSpeed() const;
    virtual float GetCenterHeight() const;
    virtual unsigned int GetStatus() const;
    virtual const char* GetAnimNameFromCollision(SIKBoneCollision* collision, bool, int);
    virtual void ReloadRHandItem(ZItem* item);
    virtual void ReloadLHandItem(ZItem* item);
    virtual bool GetActiveAnimMovement(float* matrix, float* position) const;
    virtual void GetSettingsFromAnim(ZAnimDefs* defs) const;
    virtual void CallBackAimInPosition();
    void AddFireTarget(unsigned int ref, float* position);
    void RemoveFireTarget();
    unsigned int GetFireTarget(float* position) const;
    virtual void UpdatePoolGeoms();
    virtual void SetGroupPos(const float* matrix, const float* position);
    virtual void UpdateAllDisplay();
    virtual void SetActiveUpperBody(float time);
    virtual AnimHeader* GetCurrentUBAnim(unsigned int* flags);
    virtual void CalcBonesFromMotion(const float*, const float*, const float*, const float*);
    virtual void ControlBody() = 0;
    virtual void GetSpeedModifier(float* scale);
    virtual void OnCollision(const float*, const float*, ZMoveNotify*);
    virtual void OnFootContact(const float*, const float*, bool, COLI*) = 0;
    virtual bool ControlsEnabled() const;
    virtual void GetDefaultCenterSize(float* size);
    virtual void MovementControl(float*, float*, float*, float*);
    virtual unsigned int GetNearestEnemy(const float*, const float*);
    virtual void RegisterMovement(ZMovementBase* movement);
    virtual void CreateMovements();
    virtual ZMovementBase* CreateMovementBaseMove();
    virtual ZMovementBase* CreateMovementStand();
    virtual ZMovementBase* CreateMovementGuide();
    virtual ZMovementBase* CreateMovementAction();
    virtual ZMovementBase* CreateMovementAnimation();
    virtual ZMovementBase* GetMovement(unsigned int id) const;
    virtual void SetActiveMovement(unsigned int id);

private:
    bool m_initialized;
    unsigned int m_dragBody;
protected:
    static inline const char* CollisionAnimation(SIKBoneCollision* collision)
    {
        const char* name = 0;
        switch (collision->bodyPart)
        {
        case BodyPart::Unassigned:
        case BodyPart::LeftArm:
            name = collision->positive ? "HitShoulderLeftFront" : "HitShoulderLeftBack";
            break;
        case BodyPart::RightArm:
            name = collision->positive ? "HitShoulderRightFront" : "HitShoulderRightBack";
            break;
        case BodyPart::LeftLeg:
            name = "HitLegLeftFront";
            break;
        case BodyPart::RightLeg:
            name = "HitLegRightFront";
            break;
        case BodyPart::Torso:
        case BodyPart::Head:
            name = collision->positive ? "HitTorsoFront" : "HitTorsoBack";
            break;
        }
        return name;
    }

public:
    // Access provisional. ZCloth tests the IsDead bit directly.
    int m_flags;
private:
    ZSphereImpact m_impact;
    bool m_groundContact;
    float m_collisionOffset[3];
    float m_centerSize[3];
    float m_speed[3];
    float m_centerOffset;
    float m_exSpeed[3];
    ZStackArray<256, unsigned int> m_nearItems;
    unsigned int m_activeMovement;
    unsigned int m_lastMovement;
    ZMovementBase* m_movements[32];
    float m_contactMatrix[9];
    float m_contactPosition[3];
    // MoveModify supplies both transforms. MovementControl interpolates
    // between them for SetPushBox. Member names are inferred.
    float m_pushFromMatrix[9];
    float m_pushFromPosition[3];
    float m_pushToMatrix[9];
    float m_pushToPosition[3];
    float m_pushSize[3];
    bool m_hasPushBox;
    TIMETYPE m_time;
    // PushState and PopState use a separate center relative to this contact.
    unsigned int m_savedContact;
    float m_savedCenterMatrix[9];
    float m_savedCenterPosition[3];
    bool m_disableT1;
    bool m_collisionEnabled;
    bool m_controlsEnabled;
    bool m_displayCollisionBounds;
    float m_lastDisplacement[3];
    float m_lastDistance;
    int m_collisionDisabled;
    int m_controlsDisabled;
    int m_pushDepth;
    int m_soundSet;
    LINKREFTAB* m_pool;
    LINKREFTAB* m_fireTargets;
    unsigned short m_enterItemRange;
    unsigned short m_leaveItemRange;
    unsigned short m_setBomb;
    unsigned short m_dragDeadBody;
    unsigned short m_carryDeadBody;
    unsigned short m_destroyDrag;
    unsigned short m_enableControls;
    unsigned short m_disableControls;
    unsigned short m_moveModify;
    CConsoleCommand* m_collisionInfoCommand;
    CConsoleCommand* m_godCommand;
    CConsoleCommand* m_giveAllCommand;
    CConsoleCommand* m_showRoomCommand;
    unsigned int m_roomBox;
    bool m_showRoom;
};
#pragma pack(pop)

inline int ZPlayer::GetSoundSet() const
{
    return m_soundSet;
}

inline bool ZPlayer::GetGroundContact() const
{
    return m_groundContact;
}

inline void ZPlayer::SetGroundContact(bool contact)
{
    m_groundContact = contact;
}

inline const float* ZPlayer::GetExSpeed() const
{
    return m_exSpeed;
}

inline float ZPlayer::GetCenterHeight() const
{
    return m_centerOffset;
}

inline unsigned int ZPlayer::GetStatus() const
{
    return m_flags;
}

inline bool ZPlayer::IsWalking() const
{
    return (m_flags & MoveWalk) != 0;
}

inline bool ZPlayer::IsRunning() const
{
    return (m_flags & MoveRun) ? true : false;
}

inline bool ZPlayer::IsSneaking() const
{
    return (m_flags & MoveSneak) ? true : false;
}

inline bool ZPlayer::IsDead() const
{
    return (m_flags & MoveDead) ? true : false;
}

inline bool ZPlayer::IsStanding() const
{
    return (m_flags & MoveStanding) && !(m_flags & MoveLeanShoot);
}

inline AnimHeader* ZPlayer::GetCurrentUBAnim(unsigned int*)
{
    return 0;
}

inline void ZPlayer::GetSpeedModifier(float* scale)
{
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    scale[2] = 1.0f;
}

inline void ZPlayer::OnCollision(const float*, const float*, ZMoveNotify*)
{
}

inline bool ZPlayer::ControlsEnabled() const
{
    return m_controlsEnabled;
}

#endif
