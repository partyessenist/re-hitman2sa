#ifdef REH2_RENDER_D3D
#include "engine/system/module_delete.h"
#else
#include "engine/system/module_operators.h"
#endif
#include "zbonemodifybase.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "RagdollContainer.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/drawing/zbone_inline.h"
#include "engine/geomsextend/zlnkobj_inline.h"
#include "engine/geomsextend/zbonemotion.h"
#include "engine/zstdlib/bounds_inline.h"
#include "ragdoll2.h"
#include "zprimcontrolbase.h"
#include "engine/dynamics/particle.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "renderbase.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/system/module_debug.h"
#include "engine/timetype_math.inl"
#include <string.h>
#include <new>

// The three console commands and their lifetime helpers appear in the Windows renderer.
void ZRagdollContainer::RegisterResources()
{
    m_nailgunCommand = new CConsoleCommandVar("nailgun", 0, &m_nailgun);
    g_pSysInterface->RegisterCommand(m_nailgunCommand);
    m_flymoCommand = new CConsoleCommandVar("flymo", 0, &m_timeScale);
    g_pSysInterface->RegisterCommand(m_flymoCommand);
    m_forceMultCommand = new CConsoleCommandVar("forcemult", 0, &m_forceMultiplier);
    g_pSysInterface->RegisterCommand(m_forceMultCommand);
}

void ZRagdollContainer::ReleaseResources()
{
    if (g_pSysInterface != 0)
    {
        g_pSysInterface->UnregisterCommand(m_nailgunCommand);
    }
    delete m_nailgunCommand;
    m_nailgunCommand = 0;

    if (g_pSysInterface != 0)
    {
        g_pSysInterface->UnregisterCommand(m_flymoCommand);
    }
    delete m_flymoCommand;
    m_flymoCommand = 0;

    if (g_pSysInterface != 0)
    {
        g_pSysInterface->UnregisterCommand(m_forceMultCommand);
    }
    delete m_forceMultCommand;
    m_forceMultCommand = 0;
}

ZRagdollContainer::ZRagdollContainer(int count)
{
    m_nailgun = 0;
    m_timeScale = 1.0f;
    m_forceMultiplier = 0.2f;
    m_nailgunCommand = 0;
    m_flymoCommand = 0;
    m_count = count;
    m_pool = new CRagdoll2[count];
    m_special = new CRagdoll2;
    m_inUse = new int[m_count];
    for (int index = 0; index < m_count; ++index)
    {
        m_inUse[index] = 0;
    }
    RegisterResources();
}

ZRagdollContainer::~ZRagdollContainer()
{
    delete[] m_pool;
    delete m_special;
    delete[] m_inUse;
    ReleaseResources();
}

void ZRagdollContainer::SetCheatValue(int parameter, float value)
{
    switch (parameter)
    {
    case 1: m_nailgun = value; break;
    case 2: ConstrainedParticleSystem::s_fGravity = value; break;
    case 3: m_timeScale = value; break;
    }
}

float ZRagdollContainer::GetGravityValue()
{
    return ConstrainedParticleSystem::s_fGravity;
}

CRagdoll2* ZRagdollContainer::GetRagdoll(bool special)
{
    if (special)
        return m_special->IsActive() ? 0 : m_special;

    for (int i = 0; i < m_count; ++i)
    {
        if (!m_inUse[i])
        {
            m_inUse[i] = 1;
            return m_pool + i;
        }
    }
    return 0;
}

void ZRagdollContainer::DeactivateRagdoll(CRagdoll2* ragdoll)
{
    if (ragdoll == m_special)
        m_special->Deactivate();
    else
    {
        int index = ragdoll - m_pool;
        if (index >= 0 && index < m_count)
            m_inUse[index] = 0;
    }
}

int ZRagdollContainer::PtrToNum(CRagdoll2* ragdoll)
{
    if (!ragdoll)
        return 0;
    if (ragdoll == m_special)
        return -1;
    return ragdoll - m_pool + 1;
}

CRagdoll2* ZRagdollContainer::NumToPtr(int number)
{
    if (!number)
        return 0;
    if (number == -1)
        return m_special;
    return m_pool + (number - 1);
}

bool ZRagdollContainer::Save(ZSaveGame* serializer)
{
    *serializer << m_count;
    for (int index = 0; index < m_count; ++index)
        m_pool[index].Save(serializer);
    m_special->Save(serializer);
    for (int valueIndex = 0; valueIndex < m_count; ++valueIndex)
        *serializer << m_inUse[valueIndex];
    return true;
}

bool ZRagdollContainer::Load(ZLoadGame* serializer)
{
    *serializer >> m_count;
    for (int index = 0; index < m_count; ++index)
        m_pool[index].Load(serializer);
    m_special->Load(serializer);
    for (int valueIndex = 0; valueIndex < m_count; ++valueIndex)
        *serializer >> m_inUse[valueIndex];
    return true;
}

void ZRagdollContainer::Load2()
{
    for (int index = 0; index < m_count; ++index)
        m_pool[index].Load2();
    m_special->Load2();
}

ZBoneModifyBase::ZBoneModifyBase(unsigned int boneCount)
{
    m_value = 0;
    m_forcedLODLevel = -1;
    m_lastUpdate = TIMETYPE::FromSeconds(-1.0f);
    m_lastDraw = TIMETYPE::FromSeconds(-1.0f);
    m_attachmentCount = 0;
    m_aimWeight = 0;
    m_player = 0;
    m_frameCount = 0;
    m_boneCount = boneCount;
    m_ragdoll = 0;
    m_useDefaultBones = 0;
    m_headWeight = 0.0f;
    m_depth = 0.0f;
    vset(m_previousHeadDirection, 0.0f, 0.0f, 0.0f);
    m_ragdollContainer = g_pSysInterface->m_renderer->GetRagdollContainer();
}

ZBoneModifyBase::~ZBoneModifyBase()
{
    if (m_ragdoll)
    {
        m_ragdollContainer = g_pSysInterface->m_renderer->GetRagdollContainer();
        if (m_ragdollContainer)
            m_ragdollContainer->DeactivateRagdoll(m_ragdoll);
        m_ragdoll = 0;
    }
}

int ZBoneModifyBase::GetShadowDrawLODLevel() const
{
    return m_player ? 0 : 2;
}

void ZBoneModifyBase::AddFrame(const ZDeltaBone* deltas, const AnimHeader* anim,
    float time, float blend, unsigned int flags)
{
    if (m_frameCount == MaxFrames)
        return;
    Frame& frame = m_frames[m_frameCount++];
    frame.deltas = deltas;
    frame.anim = anim;
    frame.time = time;
    frame.blend = blend;
    frame.flags = flags;
}

bool ZBoneModifyBase::Save(ZSaveGame* game)
{
    *game << m_useDefaultBones;
    *game << m_boneCount;
    *game << m_attachmentCount;
    *game << m_player;
    for (unsigned int i = 0; i != m_attachmentCount; ++i)
    {
        *game << m_attachments[i].reference;
        *game << m_attachments[i].boneId;
        *game << m_attachments[i].position;
        *game << m_attachments[i].matrix;
    }
    *game << m_ragdollContainer->PtrToNum(m_ragdoll);
    return true;
}

bool ZBoneModifyBase::Load(ZLoadGame* game)
{
    *game >> m_useDefaultBones;
    *game >> m_boneCount;
    *game >> m_attachmentCount;
    *game >> m_player;
    for (unsigned int i = 0; i != m_attachmentCount; ++i)
    {
        *game >> m_attachments[i].reference;
        *game >> m_attachments[i].boneId;
        *game >> m_attachments[i].position;
        *game >> m_attachments[i].matrix;
    }
    int number;
    *game >> number;
    m_ragdoll = m_ragdollContainer->NumToPtr(number);
    return true;
}

bool ZBoneModifyBase::DoAnimations()
{
    if (m_ragdoll != 0 || m_useDefaultBones)
        return false;
    return true;
}

bool ZBoneModifyBase::Update(ZLNKOBJ* owner, float* matrix, float* position)
{
    if (m_lastUpdate.secs == g_pSysInterface->m_frameTime.secs)
        return false;
    float delta = FrameDifference(g_pSysInterface->m_frameTime, m_lastUpdate);
    m_lastUpdate = g_pSysInterface->m_frameTime;
    if (!m_ragdoll)
        return false;
    if (m_player)
        ModuleDebugBreak();
    mreset(matrix);
    vset(position, 0.0f, 0.0f, 0.0f);
    if (m_useDefaultBones)
        return false;
    if (!m_ragdoll->Move(matrix, position, delta))
    {
        ZBone bones[MaxBones];
        m_ragdoll->HandleCalcMatsMsg(bones);
        owner->SetDefaultBones(bones, owner->GetBoneDefinitions());
        m_ragdollContainer->DeactivateRagdoll(m_ragdoll);
        m_ragdoll = 0;
        m_useDefaultBones = true;
        return false;
    }
    return true;
}

void ZBoneModifyBase::PrimChanged(ZLNKOBJ* owner)
{
    unsigned int handle = owner->m_pBaseGeom->Prim();
    m_boneCount = g_pSysInterface->m_renderer->m_frame->GetNrBones(handle);
    if (m_ragdoll)
    {
        m_ragdollContainer->DeactivateRagdoll(m_ragdoll);
        m_ragdoll = 0;
        ActivateRagdoll(owner, true, true, false);
    }
}

int ZBoneModifyBase::ActivateRagdoll(ZLNKOBJ* owner, bool enable, bool timeout, bool special)
{
    if (m_boneCount > MaxBones)
        return 0;
    if (!enable)
    {
        if (m_ragdoll)
        {
            m_ragdollContainer->DeactivateRagdoll(m_ragdoll);
            m_ragdoll = 0;
        }
        owner->ResetInactiveBones();
        if (owner->m_pBaseGeom->DrawId())
        {
            ZBone* bones = const_cast<ZBone*>(GetBones(owner));
            g_pSysInterface->m_currentRender->m_cache->CreateDefaultBones(bones, owner);
        }
        m_useDefaultBones = false;
        return 1;
    }
    if (m_ragdoll)
    {
        m_ragdoll->EnableTimeOut(timeout);
        return 1;
    }
    m_ragdoll = m_ragdollContainer->GetRagdoll(special);
    if (m_ragdoll)
    {
        m_ragdoll->Init(owner);
        m_ragdoll->Activate();
        m_ragdoll->EnableTimeOut(timeout);
        m_useDefaultBones = false;
        return 1;
    }
    return 0;
}

bool ZBoneModifyBase::IsRagdollActive()
{
    return m_ragdoll ? m_ragdoll->IsActive() : false;
}

void ZBoneModifyBase::HitRagdoll(const float* position, const float* direction, float force)
{
    if (m_ragdoll)
        m_ragdoll->Hit(position, direction, force);
}

const ZBone* ZBoneModifyBase::GetBones(const ZLNKOBJ* geometry) const
{
    if (geometry->m_pBaseGeom->DrawId() != 0)
    {
        ZDrawEntry* record = g_pSysInterface->m_currentRender->m_cache->GetDrawEntry(geometry->m_pBaseGeom);
        if (record != 0 && record->m_pBones != 0)
        {
            return record->m_pBones;
        }
    }
    unsigned int value = geometry->m_pBaseGeom->Prim();
    ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
    return service->GetGlobalPrimBones(value);
}

void ZBoneModifyBase::ResetBlendBones(const ZLNKOBJ* geometry)
{
    ZBaseGeom* base = geometry->m_pBaseGeom;
    if (base->DrawId())
    {
        ZDrawEntry* record = g_pSysInterface->m_currentRender->m_cache->GetDrawEntry(base);
        if (record && record->m_pBones)
        {
            ZBone* bones = record->m_pBones;
            ZBlendBone* blend = reinterpret_cast<ZBlendBone*>(bones + m_boneCount);
            for (unsigned int i = 0; i != m_boneCount; ++i)
            {
                blend->m_anim = 0;
                ++blend;
            }
        }
    }
}

int ZBoneModifyBase::FixParticle(int index, float* position)
{
    return m_ragdoll->FixParticle(index, position);
}

void ZBoneModifyBase::UnfixParticle(int index)
{
    if (m_ragdoll)
        m_ragdoll->UnfixParticle(index);
}

bool ZBoneModifyBase::GetParticlePos(float* position, int index)
{
    position[0] = 0.0f;
    position[1] = 0.0f;
    position[2] = 0.0f;
    if (m_ragdoll)
    {
        m_ragdoll->GetParticlePos(position, index);
        return true;
    }
    return false;
}

void ZBoneModifyBase::GetBoneMatPos(float* matrix, float* position,
    unsigned int index, const ZLNKOBJ* geometry) const
{
    unsigned int value = geometry->m_pBaseGeom->Prim();
    ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
    const unsigned char* indices = service->GetBoneIdToIndexLookup(value);
    unsigned int transform = indices[index];
    if (!GetIKBoneMatPos(matrix, position, transform, geometry))
    {
        mreset(matrix);
        position[0] = 0.0f;
        position[1] = 0.0f;
        position[2] = 0.0f;
    }
}

bool ZBoneModifyBase::GetIKBoneMatPos(float* matrix, float* position,
    unsigned int index, const ZLNKOBJ* geometry) const
{
    // The Windows lookup rejects only indices above the count.
    if (index > m_boneCount)
    {
        return false;
    }

    unsigned int value = geometry->m_pBaseGeom->Prim();
    ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
    const float* matrices = service->GetConvBones(value);

    const ZBone* records = 0;
    if (geometry->m_pBaseGeom->DrawId() != 0)
    {
        ZDrawEntry* slot = g_pSysInterface->m_currentRender->m_cache->GetDrawEntry(geometry->m_pBaseGeom);
        if (slot != 0)
        {
            records = slot->m_pBones;
        }
    }

    if (records == 0)
    {
        if (m_useDefaultBones)
        {
            ZBone local[MaxBones];
            geometry->GetDefaultBones(local);
            GetIKBone(local, matrices, index, matrix, position);
            return true;
        }
        unsigned int descriptorValue = geometry->m_pBaseGeom->Prim();
        service = g_pSysInterface->m_renderer->m_frame;
        records = service->GetGlobalPrimBones(descriptorValue);
    }
    GetIKBone(records, matrices, index, matrix, position);
    return true;
}

// In mesh space the joint orientation includes the conversion on the
// right. GetIKBone and aim sampling remove it by transposing twice.
static inline void GetIKRotation(float* target, const float* source, const float* conversion)
{
    M33 temp;
    tmat(temp, source);
    mmmul(temp, conversion);
    tmat(target, temp);
}

void ZBoneModifyBase::GetIKBone(const ZBone* records, const float* matrices,
    unsigned int index, float* matrix, float* position) const
{
    vcpy(position, records[index].m_position);
    GetIKRotation(matrix, records[index].m_matrix, BoneConversion(matrices, index));
}

void ZBoneModifyBase::SetIKBone(ZBone* records, const float* matrices,
    unsigned int index, const float* matrix, const float* position)
{
    ZBone& bone = records[index];
    vcpy(bone.m_position, position);
    mcpy(bone.m_matrix, BoneConversion(matrices, index));
    mmmul(bone.m_matrix, matrix);
}

void ZBoneModifyBase::SolveBoneChain(ZBone* global, int index, const ZBoneQuat* local,
    const SBoneDefinition* definitions) const
{
    ZBone* chain[MaxBones];
    int count = 0;
    do
    {
        ZBone* bone = global + index;
        const ZBoneQuat* transform = local + index;
        quattomat(bone->m_matrix, transform->m_rotation);
        vcpy(bone->m_position, transform->m_position);
        index = definitions[index].lPrevBoneNr;
        chain[count++] = bone;
    }
    while (index);

    chain[count] = global;
    CopyBoneTransform(global->m_matrix, global->m_position, local);
    while (count)
    {
        ZBone* parent = chain[count];
        ZBone* bone = chain[--count];
        ApplyBoneParent(bone, parent);
    }
}

void ZBoneModifyBase::SetLocalIKBone(ZBoneQuat* local, const ZBone* global, const float* matrices,
    const SBoneDefinition* definitions, unsigned int index, const float* matrix,
    const float* position) const
{
    const ZBone* parent = global + definitions[index].lPrevBoneNr;
    ZBoneQuat* bone = local + index;
    float rotation[9];
    mmmul(rotation, BoneConversion(matrices, index), matrix);
    vsub(bone->m_position, position, parent->m_position);
    vmtmul(bone->m_position, parent->m_matrix);
    mmtmul(rotation, parent->m_matrix);
    mattoquat(bone->m_rotation, rotation);
}

static inline void CopyQuaternion(float* out, const float* input)
{
    out[0] = input[0];
    out[1] = input[1];
    out[2] = input[2];
    out[3] = input[3];
}

static inline const float* LocalRotation(const float* transforms, unsigned int index)
{
    return transforms + 7 * index;
}

void ZBoneModifyBase::ResetLocalIKBone(ZBoneQuat* local, unsigned int index,
    const float* transforms) const
{
    float* rotation = local[index].m_rotation;
    transforms = LocalRotation(transforms, index);
    CopyQuaternion(rotation, transforms);
}

enum { BoundBoneCount = 10 };

static inline void GetBoundBones(unsigned int handle, unsigned char (&ids)[BoundBoneCount],
    const unsigned char*& lookup, const SBoneDefinition*& definitions)
{
    ids[0] = BoneId::HEAD;
    ids[1] = BoneId::LEFT_TOE;
    ids[2] = BoneId::RIGHT_TOE;
    ids[3] = BoneId::LEFT_FOOT;
    ids[4] = BoneId::RIGHT_FOOT;
    ids[5] = BoneId::PELVIS;
    ids[6] = BoneId::RIGHT_HAND;
    ids[7] = BoneId::LEFT_HAND;
    ids[8] = BoneId::RIGHT_UPPER_ARM;
    ids[9] = BoneId::LEFT_UPPER_ARM;
    lookup = g_pSysInterface->m_renderer->m_frame->GetBoneIdToIndexLookup(handle);
    definitions = g_pSysInterface->m_renderer->m_frame->GetBoneDefinitions(handle);
}

static inline void GetBoneBox(float* point, float* extent, const SBoneDefinition* definitions,
    const ZBone* bones, int index, bool axisAligned)
{
    vmmul(point, definitions[index].Center, bones[index].m_matrix);
    vadd(point, bones[index].m_position);
    vcpy(extent, definitions[index].Size);
    // The shadow path rotates the eight corners later.
    if (axisAligned)
        TransformBox(bones[index].m_matrix, extent);
}

static inline void GetBoxCorners(float* corners, const float* extent)
{
    vneg(corners, extent);
    vcpy(corners + 3, extent);
    corners[6] = extent[0];
    corners[7] = corners[1];
    corners[8] = corners[2];
    corners[9] = corners[0];
    corners[10] = extent[1];
    corners[11] = corners[2];
    corners[12] = extent[0];
    corners[13] = extent[1];
    corners[14] = corners[2];
    corners[15] = corners[0];
    corners[16] = corners[1];
    corners[17] = extent[2];
    corners[18] = extent[0];
    corners[19] = corners[1];
    corners[20] = extent[2];
    corners[21] = corners[0];
    corners[22] = extent[1];
    corners[23] = extent[2];
}

bool ZBoneModifyBase::CalcTightCenSize(const ZLNKOBJ* owner, float* center, float* size) const
{
    unsigned int handle = owner->m_pBaseGeom->Prim();
    if (!g_pSysInterface->m_renderer->m_frame->GetConvBones(handle))
        return false;

    unsigned char ids[BoundBoneCount];
    const unsigned char* lookup;
    const SBoneDefinition* definitions;
    GetBoundBones(handle, ids, lookup, definitions);
    const ZBone* bones = GetBones(owner);

    V3 point, extent, minimum, maximum, low;
    int index = lookup[ids[0]];
    GetBoneBox(point, extent, definitions, bones, index, true);
    REH2_BOUNDS_FROM_CENTER(minimum, maximum, point, extent);
    for (int i = 1; i != BoundBoneCount; ++i)
    {
        index = lookup[ids[i]];
        GetBoneBox(point, extent, definitions, bones, index, true);
        vsub(low, point, extent);
        vadd(point, extent);
        vmax(maximum, point);
        vmin(minimum, low);
    }
    BoundsFromMaximum(center, size, maximum, minimum);
    return true;
}

bool ZBoneModifyBase::CalcShadowProjectPlane(const ZLNKOBJ* owner, float* plane,
    const float* matrix, const float* position) const
{
    unsigned int handle = owner->m_pBaseGeom->Prim();
    if (!g_pSysInterface->m_renderer->m_frame->GetConvBones(handle))
        return false;

    unsigned char ids[BoundBoneCount];
    const unsigned char* lookup;
    const SBoneDefinition* definitions;
    GetBoundBones(handle, ids, lookup, definitions);
    const ZBone* bones = GetBones(owner);

    float left = 1.0e38f, right = -1.0e38f;
    float bottom = 1.0e38f, top = -1.0e38f;
    for (int i = 0; i != BoundBoneCount; ++i)
    {
        V3 point, extent;
        int index = lookup[ids[i]];
        GetBoneBox(point, extent, definitions, bones, index, false);

        ZBone transform;
        mmmul(transform.m_matrix, bones[index].m_matrix, matrix);
        vmmul(transform.m_position, point, matrix);
        vadd(transform.m_position, position);

        float corners[24];
        GetBoxCorners(corners, extent);
        for (int j = 0; j != 24; j += 3)
        {
            vmmul(corners + j, transform.m_matrix);
            vadd(corners + j, transform.m_position);
        }
        for (j = 0; j < 24; j += 3)
        {
            // Signed bit tests preserve the original handling of negative zero.
            if (*reinterpret_cast<int*>(corners + j + 2) > 0)
            {
                float inverse = 1.0f / corners[j + 2];
                float x = inverse * corners[j];
                if (*reinterpret_cast<int*>(corners + j) < 0)
                    left = left < x ? left : x;
                else
                    right = right > x ? right : x;
                float y = inverse * corners[j + 1];
                if (*reinterpret_cast<int*>(corners + j + 1) < 0)
                    bottom = bottom < y ? bottom : y;
                else
                    top = top > y ? top : y;
            }
        }
    }

    if (left == 1.0e38f)
        left = 0.0f;
    if (right == -1.0e38f)
        right = 0.0f;
    if (bottom == 1.0e38f)
        bottom = 0.0f;
    if (top == -1.0e38f)
        top = 0.0f;
    plane[0] = left;
    plane[1] = right;
    plane[2] = bottom;
    plane[3] = top;
    return true;
}

static inline void LimitIKDirection(float* v)
{
    v[2] = -v[2];
    if (v[2] < 0.0f)
        v[2] = -v[2];
    // Asymmetric limits in radians for 70, 60, 70 and 40 degrees.
    DVFitElip(v, 1.22173048f, 1.04719755f, 1.22173048f, 0.69813174f, 0);
    v[2] = -v[2];
}

void ZBoneModifyBase::UpdateLocalIK(ZBoneQuat* local, unsigned int handle, ZLNKOBJ* owner)
{
    if (m_aimWeight != 0.0f && static_cast<ZLNKWHANDS*>(owner)->OnlyVerticalAim())
    {
        const float* transforms =
            g_pSysInterface->m_renderer->m_frame->GetLocalPrimBonesQuats(handle);
        ResetLocalIKBone(local, 1, transforms);
    }
    if (m_headWeight != 0.0f)
    {
        const unsigned char* lookup =
            g_pSysInterface->m_renderer->m_frame->GetBoneIdToIndexLookup(handle);
        if (m_player && m_aimWeight == 0.0f)
        {
            unsigned int joint = lookup[BoneId::SPINE_1];
            float v[3];
            vnorm(v, m_headTarget);
            vmtmul(v, local->m_matrix);
            float x = (ACOS(v[0]) - 1.57079633f) * 0.5f;
            float y = (ACOS(v[1]) - 1.57079633f) * 0.3f;
            float angles[3];
            vset(angles, -x, y, 0.0f);
            vscalar(angles, m_headWeight);
            float rotation[9];
            quattomat(rotation, local[joint].m_rotation);
            mtrot(rotation, angles);
            mattoquat(local[joint].m_rotation, rotation);
        }

        const SBoneDefinition* definitions = owner->GetBoneDefinitions();
        const float* matrices = g_pSysInterface->m_renderer->m_frame->GetConvBones(handle);
        unsigned int index = lookup[BoneId::HEAD];
        ZBone global[MaxBones];
        SolveBoneChain(global, index, local, definitions);
        float matrix[9], position[3];
        GetIKBone(global, matrices, index, matrix, position);
        float direction[3];
        vsub(direction, m_headTarget, position);
        vnorm(direction);
        float* previous = m_previousHeadDirection;
        if (previous[0] != 0.0f || previous[1] != 0.0f || previous[2] != 0.0f)
            vangpul(direction, previous, direction, 0.06981317f);
        vcpy(previous, direction);

        if (m_player)
        {
            float basis[9], origin[3];
            GetIKBone(global, matrices, lookup[BoneId::NECK], basis, origin);
            if (basis[1] < 0.4f)
            {
                float factor = basis[1] - 0.2f;
                if (factor < 0.0f)
                    factor = 0.0f;
                m_headWeight = (factor * 5.0f) * m_headWeight;
            }
            vset(basis + 3, 0.0f, 1.0f, 0.0f);
            vcross(basis, basis + 6, basis + 3);
            vnorm(basis + 6, basis);
            vcross(basis, basis + 6, basis + 3);
            vmtmul(direction, basis);
            LimitIKDirection(direction);
            vmmul(direction, basis);
        }
        else
            LimitIKDirection(direction);

        float desired[9], blended[9];
        vcpy(desired + 6, direction);
        vset(desired, 0.0f, 1.0f, 0.0f);
        vcross(desired + 3, desired, desired + 6);
        vnorm(desired + 3);
        vcross(desired, desired + 6, desired + 3);
        if (m_headWeight == 1.0f)
            SetLocalIKBone(local, global, matrices, definitions, index, desired, position);
        else
        {
            mpul(blended, matrix, desired, m_headWeight);
            SetLocalIKBone(local, global, matrices, definitions, index, blended, position);
        }
        m_headWeight = 0.0f;
        m_aimWeight = 0.0f;
    }
    else
    {
        vset(m_previousHeadDirection, 0.0f, 0.0f, 0.0f);
        m_aimWeight = 0.0f;
    }
}

void ZBoneModifyBase::UpdateGlobalIK(ZBone* global, unsigned int handle, ZLNKOBJ* owner)
{
    if (!DoAnimations())
    {
        if (m_ragdoll)
            m_ragdoll->HandleCalcMatsMsg(global);
        return;
    }
    if (m_player && static_cast<ZLNKWHANDS*>(owner)->OnlyVerticalAim() &&
        !owner->GetCutSequence() && stricmp(owner->GetMeshName(), "Hitman2"))
    {
        ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
        const unsigned char* indices = service->GetBoneIdToIndexLookup(handle);
        int first = indices[BoneId::LEFT_CLAVICLE];
        int second = indices[BoneId::RIGHT_CLAVICLE];
        global[first].m_position[2] += 10.0f;
        global[second].m_position[2] += 10.0f;
    }
}

static inline REF AttachmentRef(const ZBaseGeom* geometry)
{
    return g_pSysInterface->m_engine->GeomPtrToRef(const_cast<ZBaseGeom*>(geometry));
}

// The two geometry queries ignore the bone ID. Insertion and removal match both fields.
inline bool ZBoneModifyBase::FindAttachment(unsigned int& index, REF reference, const unsigned int* id) const
{
    for (index = 0; index != m_attachmentCount; ++index)
        if ((!id || m_attachments[index].boneId == *id) &&
            m_attachments[index].reference == reference)
            return true;
    return false;
}

unsigned int ZBoneModifyBase::GetAttachedBaseGeomBoneId(const ZBaseGeom* geometry)
{
    REF reference = AttachmentRef(geometry);
    unsigned int i;
    if (FindAttachment(i, reference))
        return m_attachments[i].boneId;
    return 0;
}

bool ZBoneModifyBase::AttachBaseGeomToBone(const ZBaseGeom* geometry, unsigned int id,
    const float* matrix, const float* position)
{
    if (m_attachmentCount >= MaxAttachments)
        return false;
    REF reference = AttachmentRef(geometry);
    unsigned int i;
    if (FindAttachment(i, reference, &id))
    {
        // The release build still evaluates the name on a duplicate.
        (void)(char*)geometry->CalcTotalName(true);
        return true;
    }

    m_attachments[m_attachmentCount].reference = reference;
    m_attachments[m_attachmentCount].boneId = id;
    if (matrix)
        mcpy(m_attachments[m_attachmentCount].matrix, matrix);
    else
        mreset(m_attachments[m_attachmentCount].matrix);
    if (position)
        vcpy(m_attachments[m_attachmentCount].position, position);
    else
    {
        float* p = m_attachments[m_attachmentCount].position;
        p[0] = p[1] = p[2] = 0.0f;
    }
    ++m_attachmentCount;
    return true;
}

void ZBoneModifyBase::DetachBaseGeomFromBone(const ZBaseGeom* geometry, unsigned int id)
{
    REF reference = AttachmentRef(geometry);
    unsigned int i;
    if (FindAttachment(i, reference, &id))
    {
        --m_attachmentCount;
        if (i != m_attachmentCount)
            m_attachments[i] = m_attachments[m_attachmentCount];
        return;
    }
    (void)(geometry ? (char*)geometry->CalcTotalName(true) : 0);
}

bool ZBoneModifyBase::FindAttachedGeomMatPos(float* matrix, float* position,
    const ZBaseGeom* geometry, const ZLNKOBJ* owner) const
{
    REF reference = AttachmentRef(geometry);
    unsigned int i;
    if (FindAttachment(i, reference))
    {
        if (m_aimWeight != 0.0f && !owner->m_pBaseGeom->DrawId() &&
            m_attachments[i].boneId == BoneId::RIGHT_HAND)
        {
            vset(position, 0.0f, 160.0f, 0.0f);
            mreset(matrix);
            vsub(matrix, m_aimTarget, position);
            vnorm(matrix);
            vset(matrix + 6, 0.0f, -1.0f, 0.0f);
            vcross(matrix + 3, matrix + 6, matrix);
            vnorm(matrix + 3);
            vcross(matrix + 6, matrix + 3, matrix);
            float offset[3];
            vscalar(offset, matrix, 20.0f);
            vadd(position, offset);
        }
        else
            GetBoneMatPos(matrix, position, m_attachments[i].boneId, owner);
        return true;
    }
    return false;
}

void ZBoneModifyBase::DrawAttachedGeoms(ZLNKOBJ* owner, ZRender* render, ZCAMERA* camera, ZBone* bones,
    const float* matrix, const float* position, unsigned int handle, const void* data)
{
    ZBaseGeom* base = owner->m_pBaseGeom;
    const float* matrices = g_pSysInterface->m_renderer->m_frame->GetConvBones(handle);
    const unsigned char* indices = g_pSysInterface->m_renderer->m_frame->GetBoneIdToIndexLookup(handle);
    for (unsigned int i = 0; i != m_attachmentCount; ++i)
    {
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(m_attachments[i].reference);
        if (!geom)
            continue;
        if (geom->Control() & BaseGeomControl::Hidden)
            return;
        M33 boneMatrix;
        V3 bonePosition, offset;
        M33 attachedMatrix;
        GetIKBone(bones, matrices, indices[m_attachments[i].boneId], boneMatrix, bonePosition);
        vmmul(bonePosition, matrix);
        vadd(bonePosition, position);
        mmmul(boneMatrix, matrix);
        vmmul(offset, m_attachments[i].position, boneMatrix);
        vadd(bonePosition, offset);
        mmmul(attachedMatrix, m_attachments[i].matrix, boneMatrix);
        unsigned int count = m_attachmentCount;
        if (geom->Control() & BaseGeomControl::OwnerDraw)
            geom->GetGeom()->OwnerDraw(base, m_attachments[i].boneId, render, camera,
                attachedMatrix, bonePosition, data);
        else
            geom->GetGeom()->Draw(render, camera, attachedMatrix, bonePosition);
        if (m_attachmentCount != count)
            --i;
    }
    m_lastDraw = g_pSysInterface->m_frameTime;
}

bool ZBoneModifyBase::CheckDraw()
{
    unsigned int frame = g_pSysInterface->m_currentRender->m_cache->m_frame;
    return m_lastDraw.secs != TIMETYPE(static_cast<int>(frame)).secs;
}

static inline bool ReadFrameBone(ZAnimFileBase* file, const unsigned char* lookup,
    const AnimHeader* const& header, int slot, BONEANIM& anim, unsigned char& index)
{
    anim = file->GetBoneAnim(const_cast<AnimHeader*>(header), slot);
    index = lookup[file->GetBoneId(anim)];
    // The packed lookup uses 255 for absent bones and index zero for the root.
    return index != 255 && index != 0;
}

// Ordinary frames clear the active slot before consulting the frame.
// Keep the field reference so the read follows the store.
static inline void SetFrameDelta(ZBoneModifyBase::ZActiveBone* bone,
    const ZDeltaBone* const& deltas, unsigned char index)
{
    bone->delta = 0;
    if (deltas)
        bone->delta = deltas + index;
}

void ZBoneModifyBase::GetBonesFrames(ZAnimFileBase* file, const unsigned char* lookup,
    ZBlendBone* blend, ZActiveBone* active, ZLNKOBJ* owner, ZBone* bones)
{
    if (!DoAnimations())
        return;
    GetBoneAnims(owner, active);
    if (owner->GetCutSequence())
    {
        m_frameCount = 0;
        m_aimWeight = 0.0f;
        m_headWeight = 0.0f;
        return;
    }

    // The first override defers all remaining frames until after aiming.
    Frame* frame = m_frames;
    int i, j;
    for (i = 0; i != m_frameCount; ++frame, ++i)
    {
        if (frame->flags & BoneFrame::Override)
            break;
        int count = file->CountAnimBones(const_cast<AnimHeader*>(frame->anim));
        for (j = 0; j != count; ++j)
        {
            BONEANIM anim;
            unsigned char index;
            if (ReadFrameBone(file, lookup, frame->anim, j, anim, index))
            {
                ZActiveBone* bone = active + index;
                if (!bone->active)
                {
                    SetFrameDelta(bone, frame->deltas, index);
                    bone->anim = anim;
                    bone->time = frame->time;
                    bone->blendTime = frame->blend;
                    owner->m_motion[index].anim = 0;
                }
            }
        }
        if (frame->flags & BoneFrame::Dual)
        {
            ++i;
            ++frame;
            count = file->CountAnimBones(const_cast<AnimHeader*>(frame->anim));
            for (j = 0; j != count; ++j)
            {
                BONEANIM anim;
                unsigned char index;
                if (ReadFrameBone(file, lookup, frame->anim, j, anim, index))
                {
                    ZActiveBone* bone = active + index;
                    bone->otherAnim = anim;
                    bone->otherTime = frame->time;
                    bone->weight = frame->blend;
                }
            }
        }
    }

    AnimHeader* aim;
    ZLNKWHANDS* hands = static_cast<ZLNKWHANDS*>(owner);
    if (m_aimWeight != 0.0f && (aim = hands->GetAimAnim()) != 0)
    {
        bool vertical = hands->OnlyVerticalAim();
        // The primitive is read again after each virtual query.
        unsigned int handle = owner->m_pBaseGeom->Prim();
        const float* matrices = g_pSysInterface->m_renderer->m_frame->GetConvBones(handle);
        handle = owner->m_pBaseGeom->Prim();
        const unsigned char* indices = g_pSysInterface->m_renderer->m_frame->
            GetBoneIdToIndexLookup(handle);
        handle = owner->m_pBaseGeom->Prim();
        const float* poses =
            g_pSysInterface->m_renderer->m_frame->GetLocalPrimBonesQuats(handle);
        ZBoneQuat local;
        DepackBone(&local, blend + 1, file, active + 1);
        float position[3];
        vcpy(position, local.m_position);
        if (vertical)
        {
            mreset(bones->m_matrix);
            bones->m_position[0] = bones->m_position[1] = bones->m_position[2] = 0.0f;
            CopyQuaternion(local.m_rotation, LocalRotation(poses, 1));
        }

        M33 matrix;
        quattomat(matrix, local.m_rotation);
        GetIKRotation(matrix, matrix, BoneConversion(matrices, 1));
        mmmul(matrix, bones->m_matrix);
        vmmul(position, bones->m_matrix);
        vadd(position, bones->m_position);
        float direction[3];
        vscalar(direction, matrix, 55.0f);
        vadd(position, direction);
        vsub(direction, m_aimTarget, position);
        vnorm(direction);
        vmtmul(direction, matrix);
        float angle = GetAngle(-direction[0], direction[1]);
        float elevation = ACOS(direction[2]);

        // Five bands of 64 angular intervals, each with both endpoints.
        enum { AimIntervals = 64, AimBandFrames = AimIntervals + 1 };
        float first = angle * (1.0f / REH2_RADIANS(360.0f));
        first *= AimIntervals;
        float second = first;
        int count = file->CountAnimBones(aim);
        float blendTime = 0.05f;
        if (m_removingAim)
            blendTime = 0.3f;
        ZDeltaBone* deltas = owner->GetAnimDeltaBones(aim);
        if (vertical)
        {
            first = elevation * (AimIntervals / REH2_RADIANS(360.0f));
            for (int sample = 0; sample != count; ++sample)
            {
                BONEANIM anim;
                unsigned char index;
                if (ReadFrameBone(file, indices, aim, sample, anim, index))
                {
                    ZActiveBone* bone = active + index;
                    if (!m_removingAim)
                    {
                        SetBoneDelta(bone->delta, deltas, index);
                        bone->anim = anim;
                        bone->time = first;
                        bone->otherAnim = 0;
                    }
                    bone->blendTime = blendTime;
                }
            }
        }
        else
        {
            // The elevation bands are stored in the order 90, 135, 45, 15, 165 degrees.
            const float a15 = REH2_RADIANS(15.0f), a45 = REH2_RADIANS(45.0f);
            const float a90 = REH2_RADIANS(90.0f);
            const float a135 = REH2_RADIANS(135.0f), a165 = REH2_RADIANS(165.0f);
            const float inv45 = 1.0f / a45, inv30 = 1.0f / REH2_RADIANS(30.0f);
            float weight = 1.0f;
            if (elevation > a165)
                elevation = a165;
            else if (elevation < a15)
                elevation = a15;
            if (elevation >= a90 && elevation <= a135)
            {
                second = first + AimBandFrames;
                weight = 1.0f - (elevation - a90) * inv45;
            }
            else if (elevation >= a45 && elevation <= a90)
            {
                second = first + 2 * AimBandFrames;
                weight = (elevation - a45) * inv45;
            }
            else if (elevation >= a135 && elevation <= a165)
            {
                first += AimBandFrames;
                second += 4 * AimBandFrames;
                weight = 1.0f - (elevation - a135) * inv30;
            }
            else if (elevation >= a15 && elevation <= a45)
            {
                first += 2 * AimBandFrames;
                second += 3 * AimBandFrames;
                weight = (elevation - a15) * inv30;
            }
            for (j = 0; j != count; ++j)
            {
                BONEANIM anim;
                unsigned char index;
                if (ReadFrameBone(file, indices, aim, j, anim, index))
                {
                    ZActiveBone* bone = active + index;
                    if (!m_removingAim)
                    {
                        SetBoneDelta(bone->delta, deltas, index);
                        bone->time = second;
                        bone->anim = anim;
                        bone->otherAnim = anim;
                        bone->otherTime = first;
                        bone->weight = weight;
                    }
                    bone->blendTime = blendTime;
                }
            }
        }
    }

    for (; i != m_frameCount; ++frame, ++i)
    {
        int count = file->CountAnimBones(const_cast<AnimHeader*>(frame->anim));
        for (j = 0; j != count; ++j)
        {
            BONEANIM anim;
            unsigned char index;
            if (ReadFrameBone(file, lookup, frame->anim, j, anim, index))
            {
                ZActiveBone* bone = active + index;
                SetFrameDelta(bone, frame->deltas, index);
                bone->anim = anim;
                bone->otherAnim = 0;
                bone->time = frame->time;
                bone->blendTime = frame->blend;
                owner->m_motion[index].anim = 0;
            }
        }
    }
}

void ZBoneModifyBase::GetBoneAnims(ZLNKOBJ* owner, ZActiveBone* active)
{
    if (!DoAnimations())
        return;

    ZBoneMotionState* bone = owner->m_motion;
    owner->GetBoneDefinitions();
    active->delta = bone->delta;
    for (unsigned int index = 1; index != m_boneCount; ++index)
    {
        ++bone;
        ++active;
        active->delta = bone->delta;
        if (bone->InMotion())
        {
            ZBoneAnim* link = bone->link;
            float frames = link->m_frames;
            float end = link->m_endFrame;
            float time = link->m_sampleFrame;
            if (time < end)
                time -= BoneAnimCycle(link, time) * frames;
            else if (end != frames)
                time = FloatRemainder(end, frames);
            else
                time = end;
            active->active = true;
            active->blendTime = link->m_blendTime;
            active->time = time;
            active->anim = bone->anim;
        }
        else
        {
            active->active = false;
            active->blendTime = 0.0f;
            if (bone->anim)
            {
                active->anim = bone->anim;
                active->time = bone->time;
            }
            else
                active->anim = 0;
        }
        active->otherAnim = 0;
    }
}

#ifdef REH2_RENDER_D3D
#include "engine/zstdlib/zmath_remainder.inl"
#endif

void ZBoneModifyBase::DepackBone(ZBoneQuat* local, ZBlendBone* blend, ZAnimFileBase* file,
    const ZActiveBone* active)
{
    if (!active->anim)
    {
        CopyQuaternion(local->m_rotation, blend->m_rotation);
        vcpy(local->m_position, blend->m_position);
        return;
    }

    file->GetFramePosQuat(active->anim, false, local->m_position,
        local->m_rotation, active->time);
    Q4 otherRotation;
    V3 otherPosition;
    if (active->otherAnim)
    {
        file->GetFramePosQuat(active->otherAnim, false, otherPosition, otherRotation, active->otherTime);
        qpul(local->m_rotation, local->m_rotation, otherRotation, active->weight);
        vpul(local->m_position, local->m_position, otherPosition, active->weight);
    }
    if (active->delta)
    {
        CopyQuaternion(otherRotation, local->m_rotation);
        qmul(local->m_rotation, otherRotation, active->delta->rotation);
        vadd(local->m_position, active->delta->position);
    }

    TIMETYPE now = g_pSysInterface->m_frameTime;
    if (blend->m_anim != active->anim)
    {
        blend->m_blendStart = now;
        if (!blend->m_anim)
            blend->m_blendStart = TIMETYPE::FromSeconds(-1000.0f);
        blend->m_anim = active->anim;
    }
    float elapsed = FrameDifference(now, blend->m_blendStart);
    if (elapsed < active->blendTime)
    {
        float weight = elapsed / active->blendTime;
        weight *= weight;
        qpul(local->m_rotation, blend->m_rotation, local->m_rotation, weight);
        vpul(local->m_position, blend->m_position, local->m_position, weight);
    }
    CopyQuaternion(blend->m_rotation, local->m_rotation);
    vcpy(blend->m_position, local->m_position);
}

void ZBoneModifyBase::DepackAnimBones(ZAnimFileBase* file, ZBoneQuat* local, ZBlendBone* blend,
    ZActiveBone* active, unsigned int handle)
{
    if (DoAnimations())
    {
        ZBoneQuat* bone = local;
        for (unsigned int index = 1; index != m_boneCount; ++index)
        {
            ++active;
            ++blend;
            ++bone;
            DepackBone(bone, blend, file, active);
        }
    }
}
