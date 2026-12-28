#include "zanimfile.h"
#include "chunk.h"
#include "zstring.h"
#include "zmath.h"
#include "zmath_inline.h"
#include "zkeyspack_inline.h"
#include "engine/system/module_debug.h"
#include "engine/system/module_new.h"
#include <string.h>

ZAnimFilePack::ZAnimFilePack()
{
}

ZAnimFilePack::~ZAnimFilePack()
{
}

inline bool ZAnimFileBase::DoesAnimBelongTo(AnimHeader* pAnimHeader)
{
    return false;
}

// Only the common 12-byte prefix is present on every track.
static inline const SBoneAnimHeaderBase* BoneHeader(BONEANIM bone)
{
    return reinterpret_cast<const SBoneAnimHeaderBase*>(bone);
}

// Nonconstant positions require both offset triples, even with raw rotation.
static inline const SBoneAnimHeader* PosHeader(BONEANIM bone)
{
    return reinterpret_cast<const SBoneAnimHeader*>(bone);
}

static inline V1 FrameTime(V1 fCurTime, const SBoneAnimHeaderBase* header, bool bLoop)
{
    if (bLoop)
        fCurTime = FloatRemainder(fCurTime, header->lFrames);
    else if (fCurTime >= header->lFrames)
        fCurTime = header->lFrames;
    return fCurTime;
}

V1 ZAnimFilePack::GetFrameTime(BONEANIM BoneAnim, bool bLoop, float fTime)
{
    return FrameTime(fTime, BoneHeader(BoneAnim), bLoop);
}

inline int ZAnimFilePack::ReadOffset(int lOffsetOffsets, int lOffsetNr)
{
    // Entry zero is implicit. The remaining fields start at the high bit
    // of the byte after the field width.
    if (!lOffsetNr)
        return 0;
    char* pOffsets = m_pOffsets + lOffsetOffsets;
    int lNrBits = *pOffsets;
    int lAndValue = (1 << lNrBits) - 1;
    return ReadPackedOffset(pOffsets, lOffsetNr, lNrBits, lAndValue);
}

inline void ZAnimFilePack::DepackPosKey(float* p0, const int* pPosKey)
{
    vcpy(p0, reinterpret_cast<const float*>(pPosKey));
}

inline void ZAnimFilePack::DepackQuatKey(float* q0, const short* pQuatKey)
{
    DepackShortQuatKey(q0, pQuatKey);
}

static inline void DepackQuatKey4Chars(float* q0, const char* pQuatKey)
{
    DepackQuatComponents(q0, pQuatKey, 1.0f / 127.0f);
}

template<class T>
static inline const T& RawKey(const char* keys, int index)
{
    return reinterpret_cast<const T*>(keys)[index];
}

void ZAnimFilePack::GetFramePosQuat(BONEANIM BoneAnim, bool bLoop, float* p0, float* q0, float fTime)
{
    if (fTime < 0.0f)
        fTime = 0.0f;
    V1 fUseTime = FrameTime(fTime, BoneHeader(BoneAnim), bLoop);
    int lCurFrame = static_cast<int>(fUseTime);

    if (BoneHeader(BoneAnim)->lControl & SBoneAnimHeaderBase::RawPos)
        vcpy(p0, RawKey<V3>(m_pRawPosKeys, BoneHeader(BoneAnim)->lRawPosKeyIndex));
    else
    {
        int lPosKeyNr = ReadOffset(PosHeader(BoneAnim)->lOffsetPosOffsets, lCurFrame);
        int lPosKeyFrame = ReadOffset(PosHeader(BoneAnim)->lOffsetPosTimes, lPosKeyNr);
        if (BoneHeader(BoneAnim)->lControl & SBoneAnimHeaderBase::FloatPos)
        {
            int* pPosKey = reinterpret_cast<int*>(m_pPosKeys +
                PosHeader(BoneAnim)->lOffsetPosKeys) + 3 * lPosKeyNr;
            if (lPosKeyFrame > lCurFrame)
                ModuleDebugBreak();
            DepackPosKey(p0, pPosKey);
            if (lPosKeyFrame != BoneHeader(BoneAnim)->lFrames)
            {
                int lNextPosKeyFrame = ReadOffset(PosHeader(BoneAnim)->lOffsetPosTimes, lPosKeyNr + 1);
                V3 p1;
                DepackPosKey(p1, pPosKey + 3);
                V1 t = KeyFraction(fUseTime, lCurFrame, lPosKeyFrame, lNextPosKeyFrame);
                vpul(p0, p0, p1, t);
            }
        }
    }

    if (BoneHeader(BoneAnim)->lControl & SBoneAnimHeaderBase::RawQuat)
    {
        // Both samplers cache the index and reread the table after each store.
        int lIndex = BoneHeader(BoneAnim)->lRawQuatKeyIndex;
        q0[0] = RawKey<Q4>(m_pRawQuatKeys, lIndex)[0];
        q0[1] = RawKey<Q4>(m_pRawQuatKeys, lIndex)[1];
        q0[2] = RawKey<Q4>(m_pRawQuatKeys, lIndex)[2];
        q0[3] = RawKey<Q4>(m_pRawQuatKeys, lIndex)[3];
    }
    else
    {
        const SBoneAnimHeaderQuat* header = reinterpret_cast<const SBoneAnimHeaderQuat*>(BoneAnim);
        int lQuatOffsets = header->lOffsetQuatsOffsets;
        int lQuatKeyNr = ReadOffset(lQuatOffsets, lCurFrame);
        int lQuatKeyFrame = ReadOffset(header->lOffsetQuatsTimes, lQuatKeyNr);
        if (header->lControl & SBoneAnimHeaderBase::ShortQuat)
        {
            short* pQuatKey = reinterpret_cast<short*>(m_pQuatKeys +
                header->lOffsetQuatsKeys) + 4 * lQuatKeyNr;
            if (lQuatKeyFrame > lCurFrame)
                ModuleDebugBreak();
            DepackQuatKey(q0, pQuatKey);
            if (lQuatKeyFrame != header->lFrames)
            {
                int lNextQuatKeyFrame = ReadOffset(header->lOffsetQuatsTimes, lQuatKeyNr + 1);
                Q4 q1;
                DepackQuatKey(q1, pQuatKey + 4);
                V1 t = KeyFraction(fUseTime, lCurFrame, lQuatKeyFrame, lNextQuatKeyFrame);
                qpul(q0, q0, q1, t);
            }
        }
        else if (header->lControl & SBoneAnimHeaderBase::ByteQuat)
        {
            char* pQuatKey = m_pQuatKeys + header->lOffsetQuatsKeys + 4 * lQuatKeyNr;
            if (lQuatKeyFrame > lCurFrame)
                ModuleDebugBreak();
            DepackQuatKey4Chars(q0, pQuatKey);
            if (lQuatKeyFrame != header->lFrames)
            {
                int lNextQuatKeyFrame = ReadOffset(header->lOffsetQuatsTimes, lQuatKeyNr + 1);
                Q4 q1;
                DepackQuatKey4Chars(q1, pQuatKey + 4);
                V1 t = KeyFraction(fUseTime, lCurFrame, lQuatKeyFrame, lNextQuatKeyFrame);
                qpul(q0, q0, q1, t);
            }
        }
        else
            ModuleDebugBreak();
    }
}

static inline const char* AnimFileName(CHUNKFILE* file)
{
    return static_cast<const char*>(file->Data());
}

const char* ZAnimFilePack::GetAnimFileName() const
{
    return AnimFileName(m_pAnimFile);
}

// Provisional IDs from the Windows and PS2 animation packs.
namespace AnimChunk
{
    enum
    {
        Names = 4, Data = 5, Offsets = 6, QuaternionKeys = 7, PositionKeys = 8,
        File = 10, RawPositions = 11, RawQuaternions = 13, PrimAnims = 14, DeltaBones = 15
    };
}

bool ZAnimFilePack::Load(ZDeltaBone** pDeltaBones, const char* pFilename,
    unsigned int lPrim, CHUNKFILE* pChunkFile)
{
    *pDeltaBones = 0;
    m_pNames = static_cast<char*>(pChunkFile->FindChild(AnimChunk::Names)->Data());
    m_pDatas = static_cast<char*>(pChunkFile->FindChild(AnimChunk::Data)->Data());
    m_pOffsets = static_cast<char*>(pChunkFile->FindChild(AnimChunk::Offsets)->Data());
    m_pQuatKeys = static_cast<char*>(pChunkFile->FindChild(AnimChunk::QuaternionKeys)->Data());
    m_pPosKeys = static_cast<char*>(pChunkFile->FindChild(AnimChunk::PositionKeys)->Data());
    m_pRawPosKeys = static_cast<char*>(pChunkFile->FindChild(AnimChunk::RawPositions)->Data());
    m_pRawQuatKeys = static_cast<char*>(pChunkFile->FindChild(AnimChunk::RawQuaternions)->Data());
    if (pChunkFile->FindChild(AnimChunk::DeltaBones))
        m_pDeltaBones = static_cast<char*>(pChunkFile->FindChild(AnimChunk::DeltaBones)->Data());
    m_pEvent = 0;

    // Each binding selects a file, a primitive and an optional one-based delta offset.
    CHUNKFILE* pPrimAnimChunkFile = pChunkFile->FindChild(AnimChunk::PrimAnims);
    if (pPrimAnimChunkFile)
    {
        int lCount = pPrimAnimChunkFile->DataSize() / sizeof(ZPrimAnim);
        ZPrimAnim* pPrimAnimsList = static_cast<ZPrimAnim*>(pPrimAnimChunkFile->Data());
        for (unsigned int a = 0; a != lCount; ++a)
        {
            if (pPrimAnimsList->m_lPrim == lPrim)
            {
                unsigned int lIndex = pPrimAnimsList->m_lIndex;
                CHUNKFILE* pSearchChunkFile = pChunkFile->FirstChild();
                while (lIndex)
                {
                    if (pSearchChunkFile->GetName() == AnimChunk::File)
                        --lIndex;
                    pSearchChunkFile = pSearchChunkFile->Next();
                }
                if (!stricmpend(pFilename, AnimFileName(pSearchChunkFile)))
                {
                    if (m_pDeltaBones && pPrimAnimsList->m_lOffsetDeltaBones)
                        *pDeltaBones = reinterpret_cast<ZDeltaBone*>(
                            m_pDeltaBones + pPrimAnimsList->m_lOffsetDeltaBones - 1);
                    m_pAnimFile = pSearchChunkFile;
                    return true;
                }
            }
            ++pPrimAnimsList;
        }
    }

    int lCount = pChunkFile->ChildCount();
    CHUNKFILE* pSearchChunkFile = pChunkFile->FirstChild();
    while (lCount)
    {
        if (pSearchChunkFile->GetName() == AnimChunk::File)
        {
            if (!stricmpend(pFilename, AnimFileName(pSearchChunkFile)))
            {
                m_pAnimFile = pSearchChunkFile;
                return true;
            }
        }
        pSearchChunkFile = pSearchChunkFile->Next();
        --lCount;
    }
    return false;
}

bool ZAnimFilePack::DoesAnimBelongTo(AnimHeader* pAnimHeader)
{
    CHUNKFILE* pHeadersChunkFile = m_pAnimFile->FirstChild();
    if (pAnimHeader->m_lAnimNrInFile >= (unsigned int)pHeadersChunkFile->GetName())
        return false;
    unsigned int* pAnimOffsets = static_cast<unsigned int*>(pHeadersChunkFile->Data());
    unsigned int lCmpOffset = reinterpret_cast<char*>(pAnimHeader) - m_pDatas;
    if (pAnimOffsets[pAnimHeader->m_lAnimNrInFile] == lCmpOffset)
        return true;
    return false;
}

// File entries and FaceAnimId both carry byte offsets into the data chunk.
static inline AnimHeader* PackedAnimHeader(char* data, unsigned int offset)
{
    return reinterpret_cast<AnimHeader*>(data + offset);
}

AnimHeader* ZAnimFilePack::GetAnim(const char* pName)
{
    if (!*pName)
        return 0;

    char NoWildName[128];
    int Count = 0;
    for (unsigned int i = 0; i != strlen(pName); ++i)
        if (pName[i] != '*')
            NoWildName[Count++] = pName[i];
    NoWildName[Count] = 0;

    CHUNKFILE* pHeadersChunkFile = m_pAnimFile->FirstChild();
    unsigned int lNrAnims = pHeadersChunkFile->GetName();
    unsigned int* pAnimOffsets = static_cast<unsigned int*>(pHeadersChunkFile->Data());
    unsigned int a;
    for (a = 0; a != lNrAnims; ++a)
    {
        AnimHeader* header = PackedAnimHeader(m_pDatas, *pAnimOffsets);
        ++pAnimOffsets;
        if (!stricmp(header->Name, NoWildName))
            return header;
    }
    pAnimOffsets = static_cast<unsigned int*>(pHeadersChunkFile->Data());
    for (a = 0; a != lNrAnims; ++a)
    {
        AnimHeader* header = PackedAnimHeader(m_pDatas, *pAnimOffsets);
        ++pAnimOffsets;
        if (!striwcmp(header->Name, pName))
            return header;
    }
    return 0;
}

AnimHeader* ZAnimFilePack::GetAnimNr(int lAnimNr)
{
    CHUNKFILE* pHeadersChunkFile = m_pAnimFile->FirstChild();
    if (pHeadersChunkFile->GetName() <= lAnimNr)
        return 0;
    unsigned int* pAnimOffsets = static_cast<unsigned int*>(pHeadersChunkFile->Data());
    return PackedAnimHeader(m_pDatas, pAnimOffsets[lAnimNr]);
}

static inline int* BoneOffsets(char* data, const AnimHeader* header)
{
    return reinterpret_cast<int*>(data + static_cast<const ExAnimHeader*>(header)->lOffsets);
}

static inline SBoneAnimHeader* BoneTrack(char* data, const int* offsets, int index)
{
    return reinterpret_cast<SBoneAnimHeader*>(data + offsets[index + 1]);
}

// A byte-sized ID immediately precedes the name in the shared names chunk.
static inline const char* BoneNameRecord(const char* names, const SBoneAnimHeaderBase* bone)
{
    return names + bone->lOffsetName;
}

int ZAnimFilePack::CountAnimBones(AnimHeader* pAnimHeader)
{
    int* pAnimBoneOffsets = BoneOffsets(m_pDatas, pAnimHeader);
    return pAnimBoneOffsets[0];
}

int ZAnimFilePack::CountAnims()
{
    CHUNKFILE* pHeadersChunkFile = m_pAnimFile->FirstChild();
    return pHeadersChunkFile->GetName();
}

AnimHeader* ZAnimFilePack::GetFacialAnim(AnimHeader* pAnimHeader)
{
    if (pAnimHeader->FaceAnimId < 0)
        return 0;
    return PackedAnimHeader(m_pDatas, pAnimHeader->FaceAnimId);
}

BONEANIM ZAnimFilePack::GetBoneAnim(AnimHeader* pAnimHeader, const char* pBoneName)
{
    int* pAnimBoneOffsets = BoneOffsets(m_pDatas, pAnimHeader);
    for (int a = 0; a != pAnimBoneOffsets[0]; ++a)
    {
        SBoneAnimHeader* bone = BoneTrack(m_pDatas, pAnimBoneOffsets, a);
        const char* name = BoneNameRecord(m_pNames, bone) + 1;
        if (!striwcmp(name, pBoneName))
            return reinterpret_cast<BONEANIM>(bone);
    }
    return 0;
}

BONEANIM ZAnimFilePack::GetBoneAnim(AnimHeader* pAnimHeader, int lBoneNr)
{
    int* pAnimBoneOffsets = BoneOffsets(m_pDatas, pAnimHeader);
    SBoneAnimHeader* pBoneAnimHeader = BoneTrack(m_pDatas, pAnimBoneOffsets, lBoneNr);
    return reinterpret_cast<BONEANIM>(pBoneAnimHeader);
}

int ZAnimFilePack::GetBoneAnimNrFrames(BONEANIM BoneAnim)
{
    return BoneHeader(BoneAnim)->lFrames;
}

const char* ZAnimFilePack::GetBoneAnimName(BONEANIM BoneAnim)
{
    return BoneNameRecord(m_pNames, BoneHeader(BoneAnim)) + 1;
}

unsigned char ZAnimFilePack::GetBoneId(BONEANIM BoneAnim)
{
    return *BoneNameRecord(m_pNames, BoneHeader(BoneAnim));
}

CHUNKFILE* ZAnimFilePack::GetAnimEvent(const AnimHeader* pAnimHeader) const
{
    if (!pAnimHeader->pEventChunkFile)
        return 0;
    return reinterpret_cast<CHUNKFILE*>(m_pEvent + reinterpret_cast<int>(pAnimHeader->pEventChunkFile) - 1);
}
