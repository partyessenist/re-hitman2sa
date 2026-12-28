#ifndef RENDER_D3D_FACTORY_H
#define RENDER_D3D_FACTORY_H

#include "engine/ref.h"
#include "engine/timetype.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/boneanim.h"

class ZRender;
class ZCAMERA;
class ZSaveGame;
class ZLoadGame;
class ZLNKOBJ;
class ZRagdollContainer;
class CRagdoll2;
class ZRenderD3DMatrix3;
struct ZBone;
class ZBaseGeom;

struct ZBoneQuat;
struct SBoneDefinition;
struct ZBlendBone;
class ZAnimFileBase;
class ZDeltaBone;
struct AnimHeader;

#pragma pack(push, 1)
class ZBoneModifyBase
{
public:
    enum { MaxBones = 96, MaxFrames = 4, MaxAttachments = 8 };

    ZBoneModifyBase(unsigned int boneCount);
    ~ZBoneModifyBase();

    // Inferred inline interface used by geometry and rendering.
    void ResetFrames()
    {
        m_frameCount = 0;
        m_aimWeight = 0.0f;
    }

    void SetPlayer() { m_player = true; }
    unsigned int GetBoneCount() const { return m_boneCount; }
    void SetDepth(const float& depth) { m_depth = depth; }
    float GetDepth() const { return m_depth; }
    const int& GetForcedLODLevel() const { return m_forcedLODLevel; }

    int SetForcedLODLevel(int level)
    {
        int previous = m_forcedLODLevel;
        if (previous != level)
        {
            m_forcedLODLevel = level;
            return previous;
        }
        return level;
    }

    inline void SetHeadTarget(float weight, const float* point);
    inline void SetAimTarget(float weight, const float* point, bool removing);

    int GetShadowDrawLODLevel() const;
    bool Save(ZSaveGame* game);
    bool Load(ZLoadGame* game);
    void AddFrame(const ZDeltaBone* deltas, const AnimHeader* anim, float time, float blend, unsigned int flags);
    bool Update(ZLNKOBJ* owner, float* matrix, float* position);
    void PrimChanged(ZLNKOBJ* owner);
    int ActivateRagdoll(ZLNKOBJ* owner, bool enable, bool timeout, bool special);
    bool DoAnimations();
    void DrawAttachedGeoms(ZLNKOBJ* owner, ZRender* render, ZCAMERA* camera, ZBone* bones,
        const float* matrix, const float* position, unsigned int handle, const void* data);
    bool CheckDraw();
    bool IsRagdollActive();
    void HitRagdoll(const float* position, const float* direction, float force);
    const ZBone* GetBones(const ZLNKOBJ* geometry) const;
    bool FindAttachedGeomMatPos(float* matrix, float* position, const ZBaseGeom* geometry,
        const ZLNKOBJ* owner) const;
    bool CalcTightCenSize(const ZLNKOBJ* owner, float* center, float* size) const;
    bool CalcShadowProjectPlane(const ZLNKOBJ* owner, float* plane, const float* matrix,
        const float* position) const;
    void ResetBlendBones(const ZLNKOBJ* geometry);
    unsigned int GetAttachedBaseGeomBoneId(const ZBaseGeom* geometry);
    bool AttachBaseGeomToBone(const ZBaseGeom* geometry, unsigned int id, const float* matrix, const float* position);
    void DetachBaseGeomFromBone(const ZBaseGeom* geometry, unsigned int id);
    int FixParticle(int index, float* position);
    void UnfixParticle(int index);
    bool GetParticlePos(float* position, int index);
    void GetBoneMatPos(float* matrix, float* position, unsigned int index,
        const ZLNKOBJ* geometry) const;
    bool GetIKBoneMatPos(float* matrix, float* position, unsigned int index,
        const ZLNKOBJ* geometry) const;

    // Packed on Windows. The corresponding PS2 array has a 32-byte stride.
    struct ZActiveBone
    {
        BONEANIM anim;
        float time;
        float blendTime;
        BONEANIM otherAnim;
        float weight;
        float otherTime;
        const ZDeltaBone* delta;
        bool active;
    };
    void GetBoneAnims(ZLNKOBJ* owner, ZActiveBone* active);
    void DepackAnimBones(ZAnimFileBase* file, ZBoneQuat* local, ZBlendBone* blend,
        ZActiveBone* active, unsigned int handle);

private:
    friend class ZRenderD3DWindowState;
    void GetBonesFrames(ZAnimFileBase* file, const unsigned char* lookup, ZBlendBone* blend,
        ZActiveBone* active, ZLNKOBJ* owner, ZBone* bones);
    void UpdateLocalIK(ZBoneQuat* local, unsigned int handle, ZLNKOBJ* owner);
    void SolveBoneChain(ZBone* global, int index, const ZBoneQuat* local,
        const SBoneDefinition* definitions) const;
    void SetLocalIKBone(ZBoneQuat* local, const ZBone* global, const float* matrices,
        const SBoneDefinition* definitions, unsigned int index, const float* matrix,
        const float* position) const;
    void ResetLocalIKBone(ZBoneQuat* local, unsigned int index, const float* transforms) const;
    void UpdateGlobalIK(ZBone* global, unsigned int handle, ZLNKOBJ* owner);
    void DepackBone(ZBoneQuat* local, ZBlendBone* blend, ZAnimFileBase* file,
        const ZActiveBone* active);
    void GetIKBone(const ZBone* records, const float* matrices,
        unsigned int index, float* matrix, float* position) const;
    void SetIKBone(ZBone* records, const float* matrices,
        unsigned int index, const float* matrix, const float* position);
    bool m_player;
    TIMETYPE m_lastUpdate;
    TIMETYPE m_lastDraw;
    unsigned int m_boneCount;
    struct Frame
    {
        const AnimHeader* anim;
        const ZDeltaBone* deltas;
        float time;
        float blend;
        unsigned int flags;
    };
    Frame m_frames[MaxFrames];
    int m_frameCount;
    inline bool FindAttachment(unsigned int& index, REF reference, const unsigned int* id = 0) const;
    struct Attachment
    {
        REF reference;
        unsigned int boneId;
        M33 matrix;
        V3 position;
    };
    Attachment m_attachments[MaxAttachments];
    unsigned int m_attachmentCount;
    float m_headWeight;
    V3 m_headTarget;
    V3 m_previousHeadDirection;
    float m_aimWeight;
    V3 m_aimTarget;
    bool m_removingAim;
    int m_forcedLODLevel;
    unsigned char m_unknown_0256;
    int m_value;
    float m_depth;
    ZRagdollContainer* m_ragdollContainer;
    bool m_useDefaultBones;
    CRagdoll2* m_ragdoll;
};
#pragma pack(pop)

#endif
