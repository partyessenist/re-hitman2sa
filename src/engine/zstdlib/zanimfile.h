#ifndef REH2_ZANIMFILE_H
#define REH2_ZANIMFILE_H

#include "engine/zstdlib/boneanim.h"
#include "engine/zstdlib/zmath_types.h"

class CHUNKFILE;

// PS2 unit 1752, zanimfile.cpp. GetAnimEvent interprets a nonzero
// pEventChunkFile as a one-based offset, but Load clears the event base.
struct AnimHeader
{
    // Packed Control bits. StartAnim translates a subset to link flags.
    enum Flag
    {
        Loop = 1,
        SyncPhase = 2,
        AllowFacing = 8,
        UpperBody = 0x10,
        Facial = 0x20,
        CancelMoveFrom = 0x40,
        Sound = 0x80,
        Blend = 0x80000000
    };

    char Name[32];
    char MaxFileName[36];
    unsigned int m_lAnimNrInFile;
    int FaceAnimId;  // Byte offset in m_pDatas, negative if absent.
    CHUNKFILE* pEventChunkFile;
    V3 GroundPos;
    int BlendSpeed;
    int AnimStart;
    int AnimEnd;
    int NumBones;
    int FPS;
    V3 CycleDist;
    int Control;

    float GetBlendTime() const { return static_cast<float>(BlendSpeed) / FPS; }
};

// Last local frame index. Inclusive frame counts add one.
static inline int AnimFrameSpan(const AnimHeader* anim)
{
    return anim->AnimEnd - anim->AnimStart;
}

struct ExAnimHeader : public AnimHeader
{
    unsigned int lOffsets;
};

// Track records stop after the last group of offsets required by lControl.
struct SBoneAnimHeaderBase
{
    // Inferred names for lControl.
    enum
    {
        ShortQuat = 1,
        ByteQuat = 2,
        FloatPos = 4,
        RawPos = 8,
        RawQuat = 16
    };

    unsigned int lOffsetName;
    unsigned short lRawPosKeyIndex;
    unsigned short lRawQuatKeyIndex;
    unsigned short lFrames;
    unsigned short lControl;
};

struct SBoneAnimHeaderQuat : public SBoneAnimHeaderBase
{
    int lOffsetQuatsKeys;
    int lOffsetQuatsOffsets;
    int lOffsetQuatsTimes;
};

struct SBoneAnimHeader : public SBoneAnimHeaderQuat
{
    int lOffsetPosKeys;
    int lOffsetPosOffsets;
    int lOffsetPosTimes;
};

// Field names provisional. DepackBone reads the position after the quaternion.
class ZDeltaBone
{
public:
    Q4 rotation;
    V3 position;
};

// Animation deltas use local mesh indices, after resolving any bone ID.
static inline void SetBoneDelta(const ZDeltaBone*& result, const ZDeltaBone* deltas, int index)
{
    if (deltas)
        result = deltas + index;
    else
        result = 0;
}

// VC6 reverses the two GetBoneAnim overloads and uses one destructor slot.
class ZAnimFileBase
{
public:
    virtual ~ZAnimFileBase() {}
    virtual CHUNKFILE* GetAnimEvent(const AnimHeader* header) const = 0;
    virtual V1 GetFrameTime(BONEANIM boneAnim, bool loop, float time) = 0;
    virtual void GetFramePosQuat(BONEANIM boneAnim, bool loop, float* position, float* rotation,
        float time) = 0;
    virtual bool Load(ZDeltaBone** deltas, const char* name, unsigned int lPrim, CHUNKFILE* file) = 0;
    virtual bool DoesAnimBelongTo(AnimHeader* pAnimHeader);
    virtual AnimHeader* GetAnim(const char* name) = 0;
    virtual AnimHeader* GetAnimNr(int index) = 0;
    virtual AnimHeader* GetFacialAnim(AnimHeader* header) = 0;
    virtual int CountAnimBones(AnimHeader* header) = 0;
    virtual int CountAnims() = 0;
    virtual BONEANIM GetBoneAnim(AnimHeader* header, const char* name) = 0;
    virtual BONEANIM GetBoneAnim(AnimHeader* header, int index) = 0;
    virtual int GetBoneAnimNrFrames(BONEANIM boneAnim) = 0;
    virtual const char* GetBoneAnimName(BONEANIM boneAnim) = 0;
    virtual unsigned char GetBoneId(BONEANIM boneAnim) = 0;
};

class ZAnimFilePack : public ZAnimFileBase
{
public:
    ZAnimFilePack();
    virtual ~ZAnimFilePack();
    virtual CHUNKFILE* GetAnimEvent(const AnimHeader* pAnimHeader) const;
    virtual V1 GetFrameTime(BONEANIM BoneAnim, bool bLoop, float fTime);
    virtual void GetFramePosQuat(BONEANIM BoneAnim, bool bLoop, float* p0, float* q0, float fTime);
    virtual bool Load(ZDeltaBone** pDeltaBones, const char* pFilename, unsigned int lPrim,
        CHUNKFILE* pChunkFile);
    virtual bool DoesAnimBelongTo(AnimHeader* pAnimHeader);
    virtual AnimHeader* GetAnim(const char* pName);
    virtual AnimHeader* GetAnimNr(int lAnimNr);
    virtual AnimHeader* GetFacialAnim(AnimHeader* pAnimHeader);
    virtual int CountAnimBones(AnimHeader* pAnimHeader);
    virtual int CountAnims();
    virtual BONEANIM GetBoneAnim(AnimHeader* pAnimHeader, const char* pBoneName);
    virtual BONEANIM GetBoneAnim(AnimHeader* pAnimHeader, int lBoneNr);
    virtual int GetBoneAnimNrFrames(BONEANIM BoneAnim);
    virtual const char* GetBoneAnimName(BONEANIM BoneAnim);
    virtual unsigned char GetBoneId(BONEANIM BoneAnim);

    const char* GetAnimFileName() const;

protected:
    void DepackQuatKey(float* q0, const short* pQuatKey);
    void DepackPosKey(float* p0, const int* pPosKey);
    int ReadOffset(int lOffsetOffsets, int lOffsetNr);

private:
    struct ZPrimAnim
    {
        unsigned int m_lIndex;
        unsigned int m_lPrim;
        unsigned int m_lOffsetDeltaBones;
    };

protected:
    CHUNKFILE* m_pAnimFile;
    char* m_pNames;
    char* m_pDatas;
    char* m_pOffsets;
    char* m_pQuatKeys;
    char* m_pPosKeys;
    char* m_pRawPosKeys;
    char* m_pRawQuatKeys;
    char* m_pEvent;
    char* m_pDeltaBones;
};

// The primary file gates the lookup. An extended file takes precedence.
template<class T>
inline AnimHeader* FindAnimHeader(T* const& object, const char* name)
{
    AnimHeader* header = 0;
    if (object->GetAnimFile())
    {
        if (object->GetExAnimFile())
            header = object->GetExAnimFile()->GetAnim(name);
        if (!header)
            header = object->GetAnimFile()->GetAnim(name);
    }
    return header;
}

#endif
