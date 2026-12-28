#ifndef REH2_RAGDOLL2_H
#define REH2_RAGDOLL2_H

#include "engine/dynamics/ragdollparticle.h"
#include "engine/ref.h"
#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"

class ConstrainedParticleSystem;
class ZLNKOBJ;
class ZLoadGame;
class ZSaveGame;
struct ZBone;

#pragma pack(push, 1)
class CRagdoll2
{
public:
    CRagdoll2();
    virtual ~CRagdoll2();
    bool Save(ZSaveGame* serializer);
    bool Load(ZLoadGame* serializer);
    void Load2();
    void Setup(ZLNKOBJ* geometry);
    void Init(ZLNKOBJ* geometry);
    void End();
    void ComputeParticlePositionsSub();
    void ComputeParticlePositions();
    bool GetLinkMatPos_global(long index, float* matrix, float* position,
        float* center, float* size) const;
    void GetLocalPelvis(float* direction, float* position);
    void CalcGroundOffset(float* matrix, float* offset);
    bool Move(float* matrix, float* position, float delta);
    void Activate();
    void Deactivate() { m_active = false; }
    void EnableTimeOut(bool enable);
    int FixParticle(int index, float* position);
    void UnfixParticle(int index);
    void GetParticlePos(float* position, int index);
    void Hit(const float* position, const float* direction, float force);
    bool IsActive() const { return m_active; }
    void InitIndices();
    void SetLinkMatPosByIx(int index, float* vectors, float* position,
        ZBone* bones);
    void LinkMats(int index, ZBone* bones);
    void HandleCalcMatsMsg(ZBone* bones);

private:
    void ResetTimeOut();
    void ResetParticle(int index);

    // Cache order in InitIndices differs from both BoneId and the particle order.
    enum BoneSlot
    {
        PelvisSlot, SpineSlot, Spine1Slot, NeckSlot, HeadSlot,
        LeftClavicleSlot, LeftUpperArmSlot, LeftForearmSlot, LeftHandSlot,
        RightClavicleSlot, RightUpperArmSlot, RightForearmSlot, RightHandSlot,
        LeftThighSlot, LeftCalfSlot, LeftFootSlot, LeftToeSlot,
        RightThighSlot, RightCalfSlot, RightFootSlot, RightToeSlot,
        LeftFinger0Slot, RightFinger0Slot,
        BoneSlotCount
    };

    __forceinline void LinkIfPresent(BoneSlot slot, ZBone* bones, bool* done);

    struct BoneParticle;
    __forceinline void InitBoneParticle(int index, BoneSlot bone, bool offset, float lateral,
        BoneParticle& particle);

    int m_value;
    V3 m_initialPelvis;
    bool m_timeoutEnabled;
    bool m_active;
    int m_framesLeft;
    float m_movementThreshold;
    float m_movement;
    int m_quietFrames;
    int m_boneCount;
    TIMETYPE m_startTime;
    ZBone* m_bones;
    const ZBone* m_localBones;
    ZLNKOBJ* m_object;
    REF m_objectRef;
    bool m_hasParticles;
    int m_fixed[RagdollParticle::Count];
    int m_distantFrames[RagdollParticle::Count];
    V3 m_fixedPositions[RagdollParticle::Count];
    ConstrainedParticleSystem* m_particles;
    int m_boneIndices[BoneSlotCount];
};
#pragma pack(pop)

#endif
