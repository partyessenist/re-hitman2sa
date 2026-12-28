#ifndef REH2_ZACTOR_H
#define REH2_ZACTOR_H

#include "engine/zstdlib/extpolymath.h"
#include "zlnkwhands.h"
#include "engine/timetype.h"
#include "engine/ref.h"
#include "engine/zstdlib/zstring.h"

class CChkPntLst;
class CConsoleCommand;
class REFTAB;
struct RefRun;
struct SPathResponse;
struct SDamageInfo;
struct SHitInfo;

// ZActor_ClassInfo registers the packed Windows size and ZLNKWHANDS
// parent at 0x463510. Member names are provisional.
#pragma pack(push, 1)
class ZActor : public ZLNKWHANDS
{
    friend class ZActorIf;
    friend class ZPlayer;
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x2007d0 };

    static float m_fShowPath;

    enum ACTORSTATE { Inactive = 0, Active = 1 };
    // Distinct from ActorPath movement states. SendPathDone selects
    // these outcomes by their corresponding virtual callbacks.
    enum PathResult { PathFinished, PathCanceled, PathCanceledLockedDoor, PathError };

    struct SMoveType
    {
        // Provisional names. Only SyncPhase is tested independently here.
        enum { SyncPhase = 8, DefaultFlags = 0x400, CycleFlags = 0x40c };

        unsigned int offset;
        unsigned int flags;

        AnimHeader* GetAnimHeader() const;
    };

    struct SMoveSet
    {
        enum { Walk = 1, Run, User0, User1, Count };
        enum { MoveCount = 19 };

        unsigned int id;
        SMoveType moves[MoveCount];

        void Create(unsigned int set);
        void Remove();
        void SetMove(unsigned int type, AnimHeader* anim, unsigned int flags);
        void SetMove(unsigned int type, unsigned int offset, unsigned int flags);
        const SMoveType* GetMove(unsigned int type) const;
    };

    ZActor(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZActor();
    virtual void ClassFrameUpdate();
    virtual void CopyDataBlock(DBLK* block);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();
    virtual void GetRootPoint(float* point) const;
    virtual void GetLocalPoint(float* point) const;
    virtual void GetRootVect(float* vector) const;
    virtual void GetLocalVect(float* vector) const;
    virtual void GetRootTM(float* matrix, float* position) const;
    virtual void MoveToMatPos(const float* matrix, const float* position);
    virtual void SetRootTM(const float* matrix, const float* position);
    virtual void Hide(bool hide);
    virtual bool ShouldEmitFootDust() const;
    virtual ACTORSTATE SetActorState(ACTORSTATE state);
    virtual ACTORSTATE GetActorState() const;
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void OnCameraEnter();
    virtual void OnViewEnter();
    virtual void OnViewLeave();
    virtual unsigned int GetAnimOffset(AnimHeader*);
    virtual unsigned int GetAnimOffset(const char*);
    virtual void SetMoveSet(const SMoveSet*);
    virtual const SMoveType* GetActiveMove(unsigned int) const;
    virtual bool SetActiveMoveSet(unsigned int);
    virtual unsigned int GetActiveMoveSet() const { return m_activeMoveSet; }
    virtual void ReplaceMove(unsigned int, unsigned int, unsigned int, unsigned int);
    virtual void InitDefaultMoveSets();
    virtual unsigned int GetMoveSetId(const char*) const;
    virtual unsigned int GetMoveTypeId(const char*) const;
    virtual unsigned int GetMoveFlags(unsigned int) const;
    virtual void SetPathFinder3(void*);
    virtual void* GetPathFinder3() const;
    virtual void EnablePathFinder(bool);
    virtual void FindPath(const float*, const float*);
    virtual void OnPathFound(SPathResponse*);
    virtual void SetEndDir(const float*);
    virtual void FindNextBlocker();
    virtual void SetStopDistance(float);
    virtual void SetMoveSetChangeDistance(float);
    virtual float GetDistanceToPathEnd();
    virtual void ShootIntoGround(float*, bool);
    virtual ZBoneAnim* ActivateAnimSegment(AnimHeader*, int, float, float, float);
    virtual bool IsRightLeg();
    void UpdateDirection(float* result, const float* current, float speed);
    void UpdateBaseMoveFrame(float);
    bool ActivateBaseMove(unsigned int move);
    void UpdateBlockers();
    void UpdateFootSteps();
    void UpdatePosition();
    void UpdatePositionOffScreen();
    float UpdateTrackObj(float* point, const float* current, float distance);
    float UpdateTrackObjOffScreen(float* point, const float* current, float distance);
    virtual bool IsForwardMove(unsigned int) const;
    virtual void SetMoveSpeedMultiplier(float speed) { m_moveSpeedMultiplier = speed; }
    virtual void RemovePath(unsigned int);
    virtual void SendPathDone();
    virtual void GetMoveFromPos(float*) const;
    virtual void MoveToPosition(const float*, const float*);
    virtual void OnPathRequest(unsigned int);
    virtual void OnPathFinished(unsigned int);
    virtual void OnPathCanceled(unsigned int);
    virtual void OnPathCanceledLockedDoor(unsigned int);
    virtual void OnPathError(unsigned int);
    virtual void EnableMovePool(bool);
    virtual void ProcessDamageInfo(SDamageInfo*);
    virtual void ProcessProjectileHit(SHitInfo*);
    virtual void OnSound(REFTAB*);
    virtual unsigned int GetCurrentRoom() const { return m_currentRoom; }
    virtual void Die();
    virtual void DieByForce(const float*, const float*, float, unsigned int);
    virtual void Resurrect();
    virtual unsigned int GetActorList() const { return m_actorList; }
    REF GetInitialRefPos() const { return m_initialRefPos; }
    virtual int GetActorSoundSet();
    virtual int GetActorVoicePitch() { return m_voicePitch; }
    virtual SREF PlaySound(char* name);
    virtual SREF PlaySoundSpeech(char* name, unsigned int event);
    virtual void LookAt(REF);
    virtual AnimHeader* GetCurrentUBAnim() const;
    virtual bool ActivateRagdoll(bool enable, bool timeout, bool special);

protected:
    // Each Die implementation performs both calls, even when RemovePath
    // already sent its own notification.
    void CancelPathOnDeath()
    {
        RemovePath(PathCanceled);
        SendPathDone();
    }

private:
    inline void SetInView(bool visible);
    inline void ReadMoveSet(unsigned int handle);
    inline int FindActorSound(const char* name) const;
    SREF PlayClothesSound();
    REFTAB* PathLines() const { return m_pathLines; }
    void ClearPathLines();
    void ClearPathLines(RefRun& it);
    bool CheckGroundHeight(float* point);
    bool NeedsGroundUpdate() const;
    void ApplyGroundMotion(float* matrix, float* point, const float* pos);
    void UpdateGroundHeight(float* point);

    MYSTR m_status;
    struct MoveOverride
    {
        unsigned int set;
        unsigned int type;
        SMoveType move;
    };

    const SMoveSet* m_moveSets[SMoveSet::Count];
    unsigned int m_activeMoveSet;
    MoveOverride m_replacements[4];
    void* m_pathFinder;
    unsigned short m_pathResponse;
    unsigned short m_damageInfo;
    unsigned short m_projectileHit;
    unsigned short m_canPenetrate;
    unsigned short m_pathRequest;
    unsigned short m_pathFinished;
    unsigned short m_pathCanceled;
    unsigned short m_pathCanceledLockedDoor;
    unsigned short m_pathError;
    unsigned short m_pathOpenDoor;
    unsigned short m_isOpen;
    unsigned short m_seProjectileHit;
    CConsoleCommand* m_scriptPlotCommand;
    CConsoleCommand* m_showPathCommand;
    unsigned short m_viewEnter;
    unsigned short m_viewLeave;
    int m_soundSet;
    int m_voicePitch;
    float m_lastStepFrame;
    struct MovePoolEntry
    {
        float position[3];
        float matrix[9];
        float radius;
        float weight;
        float lastPosition[3];
        bool active;
    };

    unsigned int m_updatePhase;
    MovePoolEntry* m_movePool;
    float m_radius;
    float m_weight;
    unsigned int m_viewCount;
    bool m_updateParent;
    TIMETYPE m_lastUpdate;
    TIMETYPE m_unknown_0560;
    REF m_lookAt;
    unsigned int m_moveState;
    unsigned int m_baseMove;
    unsigned int m_failedBaseMove;
    ACTORSTATE m_state;
    REF m_initialRefPos;
    float m_moveFrom[3];
    float m_direction[3];
    float m_pathTightness;
    float m_trackDirection[3];
    float m_moveSpeedMultiplier;
    bool m_usePathFinder;
    unsigned int m_requestId;
    CChkPntLst* m_path;
    bool m_hasEndDir;
    float m_endDir[3];
    float m_turnStartDir[3];
    float m_stopDistance;
    float m_moveSetChangeDistance;
    unsigned int m_blocker;
    float m_blockerDistance;
    bool m_shootIntoGround;
    unsigned int m_groundFlags;
    bool m_groundMiss;
    bool m_shootIntoDynamic;
    bool m_forceGroundUpdate;
    COLI m_ground;
    float m_previousGroundY;
    float m_groundY;
    float m_groundDistance;
    float m_stop;
    float m_stopLeft;
    float m_stopRight;
    float m_longestStop;
    float m_pathDistance;
    bool m_useMoveFrom;
    unsigned int m_pathResult;
    REFTAB* m_pathLines;
    bool m_forceLock;
    bool m_forceOpen;
    unsigned int m_lockedDoor;
    REF m_currentRoom;
    REF m_actorList;
    float m_moveStep;
    unsigned char m_unknown_068a[0x6a2 - 0x68a];
    AnimHeader* m_defaultUpperBody;
    float m_phase;
    float m_cycleTime;
    float m_moveSpeed;
    float m_blendTime;
    float m_startPhase;
    float m_turnBlend;
    float m_forwardSpeed;
    bool m_reverse;
    bool m_rightStep;
    bool m_leftStep;
    int m_slope;
    bool m_movesChanged;
};
#pragma pack(pop)

#endif
