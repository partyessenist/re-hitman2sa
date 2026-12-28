#ifndef REH2_ZLNKOBJ_H
#define REH2_ZLNKOBJ_H

#include "engine/geomsbase/zstdobj.h"
#include "engine/timetype.h"
#include "engine/ref.h"
#include "engine/zstdlib/boneanim.h"
#include "engine/zstdlib/zmath_types.h"
#include "hitman2/characters/gameentity.h"

class ZAnimFilePack;
struct AnimHeader;
class ZDeltaBone;

struct ZBoneAnim;
class ZSaveGame;
class ZLoadGame;
class LINKSORTREFTAB;
class LINKREFTAB;

class ZBoneModifyBase;
struct SBoneDefinition;
struct ZBone;
struct ZBoneMotionState;

#pragma pack(push, 1)
class ZLNKOBJ : public ZSTDOBJ
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x200006 };

    ZLNKOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZLNKOBJ();
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void PushState();
    virtual void PopState();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void CalcCenSize();
    virtual void InitObjMatBone();
    virtual void CloseObjMatBone();
    virtual AnimHeader* GetAnim(const char* name) const;
    virtual void StopAllAnims();
    virtual ZBoneAnim* ActivateAnimSegment(AnimHeader*, int, float, float, float);
    virtual ZBoneAnim* ActivateAnimSegment(const char*, int, float, float);
    virtual ZBoneAnim* ActivateAnim(AnimHeader*, int);
    virtual ZBoneAnim* ActivateAnim(const char*, int);
    virtual ZBoneAnim* ActivateAnimOnce(const char* name, int flags);
    virtual bool SetActiveAnimDestination(const float* matrix, const float* position, float time);
    virtual bool CheckActiveAnim(AnimHeader* anim, int flags);
    virtual bool CheckActiveAnim(const char* name, int flags);
    virtual void SetBoneFrameBlend(AnimHeader* anim, float time, float blend, bool absolute, unsigned int flags);
    virtual void SetDualFrame(AnimHeader* first, float firstTime, AnimHeader* second, float secondTime,
        float secondBlend, float firstBlend);
    virtual ZBoneModifyBase* GetBoneModifier() const;
    virtual int SetForcedLODLevel(int level);
    virtual void InitAnimSound();
    virtual ZGEOM* GetAnimSoundGroup(const char* file, char* name, ZGROUP* group);
    virtual void StartAnimSound(char* name, int flags);
    virtual void UpdateAnimSound();
    virtual void StopAnimSound(char* name, int flags);
    virtual void StopAllAnimsSound();
    virtual unsigned int CheckLineCollision(float*, const float*, const float*) const;
    virtual unsigned int CheckLineCollision(float*, const float*, const float*, float*) const;
    virtual float GetLastFrameMovedDistance(float* distance);
    virtual void GetDefaultBones(ZBone* bones) const;
    virtual void SetDefaultBones(const ZBone* bones, const SBoneDefinition* definitions);
    virtual ZDeltaBone* GetAnimDeltaBones(AnimHeader* anim);
    virtual void GetBoneMatPos(float* matrix, float* position, unsigned int id) const;
    virtual bool AttachBaseGeomToBone(const ZBaseGeom* geometry, unsigned int id, const float* matrix, const float* position);
    virtual void DetachBaseGeomFromBone(const ZBaseGeom* geometry, unsigned int id);
    virtual unsigned int GetAttachedBaseGeomBoneId(const ZBaseGeom* geometry);
    virtual bool GetAttachedGeomMatPos(const ZBaseGeom* geometry, float* matrix, float* position) const;
    virtual bool DisplayBone(unsigned int index, bool display);
    virtual void GetFocusMatPos(float* matrix, float* position);
    virtual void GetRootFocusMatPos(float* matrix, float* position);
    virtual int GetBoneNrFromId(unsigned char id) const;
    virtual int GetBoneFromPoint(const float* point) const;
    virtual const char* GetBoneName(int index) const;
    virtual ZAnimFilePack* GetAnimFile();
    virtual ZAnimFilePack* GetExAnimFile();
    virtual const ZBone* GetOrigLocalBones() const;
    virtual const SBoneDefinition* GetBoneDefinitions() const;
    virtual void CopyGeometryFrom(ZGEOM* source);
    virtual void CopyPoseFrom(ZLNKOBJ* source);
    virtual bool ChangeMesh(const char* name, const char* variant);
    virtual bool ChangeMesh(ZGROUP* group);
    virtual const char* GetMeshName() const { return m_meshName; }
    virtual void CopyAnimFilePointersFrom(ZLNKOBJ* source);
    virtual void PrintAllBoneNames() const;
    virtual void SetAnimFile(ZAnimFilePack* file, ZDeltaBone* deltas);
    virtual void SetExAnimFile(ZAnimFilePack* file, ZDeltaBone* deltas);
    virtual ZAnimFilePack* LoadAnimFile(const char* name, ZDeltaBone** deltas);
    virtual void SetCutSequence(bool enable);
    virtual bool GetCutSequence();
    virtual void MoveToMatPos(float* matrix, float* position);
    virtual void SetRootTMParent(float* matrix, float* position);
    virtual bool EventCallBack(ZBoneAnim* link, float start, float time, void* data);
    typedef bool (ZLNKOBJ::*BoneAnimCallBack)(ZBoneAnim*, float, float, unsigned int);
    virtual unsigned int BoneAnimCallBackToId(BoneAnimCallBack callback) { return 0; }
    virtual BoneAnimCallBack BoneAnimIdToCallBack(unsigned int id) { return 0; }
    virtual void CalcShadowProjectPlane(float* plane, const float* position, const float* direction) const;
    virtual void CalcTightCenSize(float* center, float* size) const;
    virtual unsigned int GetBoneControl(int index) const;
    virtual bool CheckBoneMotion() const;
    virtual bool CheckBoneMotion(int index) const;
    virtual void UpdateGeometry(bool update);
    virtual void ResetAllAnimBones();
    virtual void ResetInactiveBones();
    virtual void ExecuteCallBack(const char* name);
    virtual float GetBoneVolume(int index);
    virtual void EndMatBoneMotion(int index, bool reset);
    virtual void AnimEnd(const char* name, int flags);
    virtual bool UpdateAnimationsAndGroundLink();
    virtual bool StartAnim(ZBoneAnim* link, int flags);
    virtual bool StartMatBoneMotion(AnimHeader* header, BONEANIM anim, int index, ZBoneAnim* link);

    void SetGroundBone(const float* matrix);
    void GetGroundBone(float* matrix) const;

    inline const ZBoneMotionState* GetBoneMotion(int index) const;
    const int& GetBoneCount() const { return m_boneCount; }
    // The reference keeps the original byte load in the player state tests.
    const bool& InCutSequence() const { return m_cutSequence; }
    GameEntity* GetGameEntity() const { return m_blood; }
    void SetBloodAmount(float amount) { m_blood->m_amount = amount; }

private:
    __forceinline void BlendGroundDestination(float* matrix, float* position,
        float* previous, float* current, float* from, float* origin, float* point);
    inline void AllocBoneMotions();
    void LorteTest();
    inline void ReadGroundBoneMotion(float previous, float time);
    inline void ReadGroundBoneBlendFrame(float* matrix, float* position, float time);
    inline void GetGroundMatPos(float* matrix, float* position) const;
    inline void UpdateAnimSoundRef(REF ref);
    const ZBone* GetBones() const;
    friend class ZBoneModifyBase;
    friend class ZDrawBaseGeoms;
    friend class ZLinkIf;
    LINKREFTAB* m_anims;
    ZBoneMotionState* m_motion;
    int m_boneCount;

protected:
    // Provisional access for the player, actor and boid subclasses.
    M33 m_groundMatrix;
    V3 m_groundPosition;
    GameEntity* m_blood;
    const char* m_meshName;

private:
    ZAnimFilePack* m_animFile;
    ZAnimFilePack* m_exAnimFile;
    ZDeltaBone* m_deltas;
    ZDeltaBone* m_exDeltas;

protected:
    ZBoneModifyBase* m_boneModifier;

private:
    bool m_cutSequence;
    ZAnimFilePack* m_savedAnimFile;
    ZAnimFilePack* m_savedExAnimFile;
    ZDeltaBone* m_savedDeltas;
    ZDeltaBone* m_savedExDeltas;
    M33 m_animGroundMatrix;
    V3 m_animGroundPosition;
    M33 m_destinationMatrix;
    V3 m_destinationPosition;
    float m_destinationTime;
    float m_destinationStart;
    ZGROUP* m_animSound;
    ZGROUP* m_animSoundAllLevels;
    int m_nextSoundCycle;
    unsigned short m_startSoundMessage;

protected:
    unsigned short m_animEndMessage;

private:
    REF m_animSounds[3];
};
#pragma pack(pop)

// Both builds serialize the first 0x6c bytes. The pointer fields that
// follow are restored separately or provided by the caller.
struct ZBoneAnim
{
    // Activation arguments and the resulting m_control bits.
    // These names describe their observed uses on both platforms.
    enum Flag
    {
        StartNow = 1,
        SkipBlend = 2,
        Loop = 4,
        SyncPhase = 8,
        UseHeaderLoop = 0x10,
        BlockMovementAnim = 0x20,
        RemoveAimImmediately = 0x100,
        AllowFacing = 0x200,
        RespectPriority = 0x400,
        Priority = 0x800,
        NotifyMovement = 0x1000
    };

    enum { Queued = -2, Finished = -1 };

    void Create(ZLNKOBJ* owner, const char* name);
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void AddCallBack(float time, ZLNKOBJ::BoneAnimCallBack callback, unsigned int data);
    void AddCallBackAlways(float time, ZLNKOBJ::BoneAnimCallBack callback, unsigned int data);
    void Destroy(bool notify);
    void UpdateCallBacks(float time);

    struct CallBack
    {
        unsigned int data;
        int always;
        ZLNKOBJ::BoneAnimCallBack function;
    };

    inline CallBack* InsertCallBack(float time);

    // Callbacks can stop playback or clamp the sampled pose independently.
    float m_previousSampleFrame;
    float m_playbackFrame;
    float m_sampleFrame;
    int m_frames;
    ZDeltaBone* m_deltas;
    unsigned int m_control;
    float m_endFrame;
    TIMETYPE m_startTime;
    float m_inverseFrames;
    float m_lastCallbackFrame;
    float m_speed;
    float m_blendTime;
    float m_firstFrame;
    float m_lastFrame;
    V3 m_cycleDist;
    int m_activeBones;
    unsigned int m_animID;
    char m_name[32];
    LINKSORTREFTAB* m_callbacks;
    AnimHeader* m_header;
    ZLNKOBJ* m_owner;
};

// RunNxtRefPtr includes the reference word. Add returns the payload.
struct ZBoneAnimEntry
{
    int flags;
    ZBoneAnim anim;
};

#endif
