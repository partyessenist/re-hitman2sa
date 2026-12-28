#ifdef REH2_RENDER_D3D
#include "engine/system/module_delete.h"
#else
#include "engine/system/module_operators.h"
#endif
#include "ragdoll2.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "zbonemodifybase.h"
#include "engine/geomsextend/zlnkobj.h"
#include "zprimcontrolbase.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/zbone_inline.h"
#include "engine/dynamics/particle.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/drawing/renderbasedll.h"
#include "RagdollContainer.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/timetype_math.inl"
#include <new>
#include <string.h>

inline void CRagdoll2::ResetParticle(int index)
{
    m_fixed[index] = 0;
    m_distantFrames[index] = 0;
}

CRagdoll2::CRagdoll2()
{
    m_timeoutEnabled = false;
    m_value = 0;
    m_particles = 0;
    m_object = 0;
    m_objectRef = 0;
    m_active = false;
    for (int index = 0; index < RagdollParticle::Count; ++index)
    {
        ResetParticle(index);
        vset(m_fixedPositions[index], 0.0f, 0.0f, 0.0f);
    }
}

CRagdoll2::~CRagdoll2()
{
    End();
}

inline void CRagdoll2::ResetTimeOut()
{
    m_framesLeft = 1000;
    m_movementThreshold = 150.0f;
    m_movement = 1500.0f;
    m_quietFrames = 0;
}

void CRagdoll2::Activate()
{
    m_timeoutEnabled = true;
    ResetTimeOut();
    m_active = true;
}

void CRagdoll2::EnableTimeOut(bool enable)
{
    if (m_timeoutEnabled)
    {
        m_timeoutEnabled = enable;
        return;
    }
    m_timeoutEnabled = enable;
    if (enable)
        ResetTimeOut();
}

int CRagdoll2::FixParticle(int index, float* position)
{
    if (m_fixed[index] != 1)
    {
        m_fixed[index] = 1;
        m_distantFrames[index] = 0;
    }
    else
    {
        float current[3];
        m_particles->GetParticlePos(index, current);
        if (g_pSysInterface->m_renderer->GetRagdollContainer()->GetNailgunValue() < 0.1f &&
            vdist(position, current) > 50.0f)
        {
            if (++m_distantFrames[index] >= 20)
            {
                m_fixed[index] = 0;
                return 0;
            }
        }
        else
            m_distantFrames[index] = 0;
    }
    vcpy(m_fixedPositions[index], position);
    return 1;
}

void CRagdoll2::UnfixParticle(int index)
{
    m_fixed[index] = 0;
}

void CRagdoll2::GetParticlePos(float* position, int index)
{
    m_particles->GetParticlePos(index, position);
}

bool CRagdoll2::Move(float* matrix, float* position, float delta)
{
    if (!m_active)
        return false;
    for (int i = 0; i < RagdollParticle::Count; ++i)
    {
        switch (m_fixed[i])
        {
        default:
            m_particles->SetParticleMass(i, 1.0f);
            break;
        case 1:
            m_particles->SetParticleMass(i, Particle::FixedMass);
            float current[3], offset[3];
            m_particles->GetParticlePos(i, current);
            vsub(offset, m_fixedPositions[i], current);
            float length = vlen(offset);
            if (g_pSysInterface->m_renderer->GetRagdollContainer()->GetNailgunValue() < 0.1f)
            {
                if (length > 10.0f)
                    vscalar(offset, 10.0f / length);
            }
            else if (length > 50.0f)
                vscalar(offset, 50.0f / length);
            vadd(current, offset);
            m_particles->SetParticlePos(i, current);
            break;
        }
    }

    if (delta > 0.03)
        delta = 0.03f;
    if (delta < 0.005)
        delta = 0.005f;
    if (m_framesLeft > 0)
        --m_framesLeft;
    float factor = g_pSysInterface->m_renderer->GetRagdollContainer()->GetTimeScale();
    float movement = m_particles->Move(delta * factor);
    m_movement = m_movement * 0.9f + movement;
    if (m_movement < m_movementThreshold * 10.0f)
        ++m_quietFrames;
    else
        m_quietFrames = 0;
    m_movementThreshold *= 1.002f;
    if (m_movementThreshold > 300.0f)
        m_movementThreshold = 300.0f;
    if ((m_quietFrames > 20 || !m_framesLeft) && m_timeoutEnabled)
        Deactivate();
    if (!m_active)
        return false;
    CalcGroundOffset(matrix, position);
    return true;
}

void CRagdoll2::CalcGroundOffset(float* matrix, float* offset)
{
    float local[3], direction[3];
    GetLocalPelvis(local, offset);
    float elapsed = AsSeconds(g_pSysInterface->m_frameTime - m_startTime);
    float forward[3] = {0.0f, 0.0f, 1.0f};
    if (elapsed < 1.0f)
    {
        // The separate copy keeps the vpul and vscalar arguments in one float.
        float blend = elapsed;
        blend = 1.0f - blend;
        vpul(local, matrix, forward, blend);
        vscalar(direction, m_initialPelvis, blend);
        vsub(offset, direction);
    }

    vangpul(direction, forward, local, g_pSysInterface->m_frameDelta * 0.34906587f);
    createmat(matrix, direction, 0);
    float length = vnorm(offset);
    float limit = g_pSysInterface->m_frameDelta * 2000.0f;
    if (length > limit)
        length = limit;
    vscalar(offset, length);
}

bool CRagdoll2::Save(ZSaveGame* serializer)
{
    *serializer << g_pSysInterface->m_engine->GeomPtrToRef(m_object);
    *serializer << m_initialPelvis;
    m_hasParticles = m_particles != 0;
    *serializer << m_active;
    *serializer << m_hasParticles;
    if (m_active && m_hasParticles)
        m_particles->Save(serializer);
    return true;
}

bool CRagdoll2::Load(ZLoadGame* serializer)
{
    *serializer >> m_objectRef;
    *serializer >> m_initialPelvis;
    m_particles = new ConstrainedParticleSystem;
    *serializer >> m_active;
    *serializer >> m_hasParticles;
    if (m_active && m_hasParticles)
        m_particles->Load(serializer);
    return true;
}

void CRagdoll2::Load2()
{
    void* geometry = g_pSysInterface->m_engine->GeomRefToPtr(m_objectRef);
    if (m_hasParticles)
    {
        Setup(static_cast<ZLNKOBJ*>(geometry));
        m_bones = 0;
    }
    if (m_active)
    {
        EnableTimeOut(true);
    }
}

void CRagdoll2::Setup(ZLNKOBJ* geometry)
{
    for (int index = 0; index != RagdollParticle::Count; ++index)
        ResetParticle(index);
    if (geometry != 0)
    {
        m_object = geometry;
        unsigned int value = geometry->m_pBaseGeom->Prim();
        m_localBones = g_pSysInterface->m_renderer->m_frame->GetLocalPrimBones(value);
        m_bones = const_cast<ZBone*>(m_object->GetBoneModifier()->GetBones(m_object));
        m_boneCount = m_object->GetBoneCount();
        m_startTime = g_pSysInterface->m_frameTime;
        InitIndices();
        if (m_particles == 0)
        {
            m_particles = new ConstrainedParticleSystem;
        }
    }
}

void CRagdoll2::Init(ZLNKOBJ* geometry)
{
    Setup(geometry);
    ComputeParticlePositions();
    m_bones = 0;
}

inline void CRagdoll2::End()
{
    delete m_particles;
}

bool CRagdoll2::GetLinkMatPos_global(long index, float* matrix, float* position,
    float* center, float* size) const
{
    const SBoneDefinition& definition = m_object->GetBoneDefinitions()[index];
    if (center)
        vcpy(center, definition.Center);
    if (size)
        vcpy(size, definition.Size);
    CopyBoneTransform(matrix, position, m_bones, index);
    m_object->GetRootMatPos(matrix, position);
    return true;
}

void CRagdoll2::Hit(const float* position, const float* direction, float force)
{
    Activate();
    float impulse[3];
    vcpy(impulse, direction);
    impulse[1] += vlen(direction) * 0.3f;
    ZRagdollContainer* container = g_pSysInterface->m_renderer->GetRagdollContainer();
    float impulseScale = container->GetForceMultiplier();
    m_particles->BlowDirBomb(position, force * impulseScale, impulse);

    if (g_pSysInterface->m_renderer->GetRagdollContainer()->GetNailgunValue() >= 0.1f)
    {
        float ray[3], origin[3];
        vnorm(ray, direction);
        ray[1] += 0.4f;
        m_particles->GetParticlePos(RagdollParticle::Head, origin);
        COLI hit;
        vcpy(hit.lp, origin);
        vscalar(hit.ln, ray, 4000.0f);
        hit.m_bBothSides = false;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
            &hit, GT_StdObjs, GeomCollision::Hero, GeomType::StdObj, true, false))
        {
            vcpy(origin, hit.cp);
            vaddscalar(origin, ray, -20.0f);
            FixParticle(RagdollParticle::RightWrist, origin);
        }
    }
}

// Provisional view of the five arrays reused at the 16 setter sites.
struct CRagdoll2::BoneParticle
{
    V3 position, center, velocity, size;
    M33 matrix;
};

__forceinline void CRagdoll2::InitBoneParticle(int index, BoneSlot bone, bool offset, float lateral,
    BoneParticle& particle)
{
    // Both builds transform the center for every successful lookup.
    // Only the four explicitly offset positions use it in the final sum.
    if (GetLinkMatPos_global(m_boneIndices[bone], particle.matrix, particle.position,
                              particle.center, particle.size))
    {
        if (offset)
        {
            if (lateral != 0.0f && particle.size[1] < 10.0f)
                particle.size[1] = 10.0f;
            particle.center[0] = 0.0f;
            particle.center[1] = lateral != 0.0f ? particle.size[1] * lateral : 0.0f;
            particle.center[2] = 0.0f;
        }
        vmmul(particle.center, particle.matrix);
        if (offset)
            vadd(particle.position, particle.center);
        m_particles->SetParticlePos(index, particle.position);
        m_particles->SetParticleOldPos(index, particle.position);
        m_particles->SetParticleVel(index, particle.velocity);
    }
}

void CRagdoll2::ComputeParticlePositionsSub()
{
    using namespace RagdollParticle;
    BoneParticle particle;
    vset(particle.velocity, 0.0f, 0.0f, 0.0f);

    InitBoneParticle(Head, HeadSlot, true, 0.0f, particle);
    InitBoneParticle(Neck, NeckSlot, true, 0.0f, particle);
    InitBoneParticle(RightShoulder, RightUpperArmSlot, false, 0.0f, particle);
    InitBoneParticle(LeftShoulder, LeftUpperArmSlot, false, 0.0f, particle);
    InitBoneParticle(RightElbow, RightForearmSlot, false, 0.0f, particle);
    InitBoneParticle(LeftElbow, LeftForearmSlot, false, 0.0f, particle);
    InitBoneParticle(RightWrist, RightHandSlot, false, 0.0f, particle);
    InitBoneParticle(LeftWrist, LeftHandSlot, false, 0.0f, particle);
    InitBoneParticle(RightWaist, SpineSlot, true, -0.8f, particle);
    InitBoneParticle(LeftWaist, SpineSlot, true, 0.8f, particle);
    InitBoneParticle(RightHip, RightThighSlot, false, 0.0f, particle);
    InitBoneParticle(LeftHip, LeftThighSlot, false, 0.0f, particle);
    InitBoneParticle(RightKnee, RightCalfSlot, false, 0.0f, particle);
    InitBoneParticle(LeftKnee, LeftCalfSlot, false, 0.0f, particle);
    InitBoneParticle(RightAnkle, RightFootSlot, false, 0.0f, particle);
    InitBoneParticle(LeftAnkle, LeftFootSlot, false, 0.0f, particle);
}

void CRagdoll2::InitIndices()
{
    m_boneIndices[PelvisSlot] = m_object->GetBoneNrFromId(BoneId::PELVIS);
    m_boneIndices[SpineSlot] = m_object->GetBoneNrFromId(BoneId::SPINE);
    m_boneIndices[Spine1Slot] = m_object->GetBoneNrFromId(BoneId::SPINE_1);
    m_boneIndices[NeckSlot] = m_object->GetBoneNrFromId(BoneId::NECK);
    m_boneIndices[HeadSlot] = m_object->GetBoneNrFromId(BoneId::HEAD);
    m_boneIndices[LeftClavicleSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_CLAVICLE);
    m_boneIndices[LeftUpperArmSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_UPPER_ARM);
    m_boneIndices[LeftForearmSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_FOREARM);
    m_boneIndices[LeftHandSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_HAND);
    m_boneIndices[RightClavicleSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_CLAVICLE);
    m_boneIndices[RightUpperArmSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_UPPER_ARM);
    m_boneIndices[RightForearmSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_FOREARM);
    m_boneIndices[RightHandSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_HAND);
    m_boneIndices[LeftThighSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_THIGH);
    m_boneIndices[LeftCalfSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_CALF);
    m_boneIndices[LeftFootSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_FOOT);
    m_boneIndices[LeftToeSlot] = m_object->GetBoneNrFromId(BoneId::LEFT_TOE);
    m_boneIndices[RightThighSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_THIGH);
    m_boneIndices[RightCalfSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_CALF);
    m_boneIndices[RightFootSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_FOOT);
    m_boneIndices[RightToeSlot] = m_object->GetBoneNrFromId(BoneId::RIGHT_TOE);
    m_boneIndices[LeftFinger0Slot] = m_object->GetBoneNrFromId(BoneId::LEFT_FINGER_0);
    m_boneIndices[RightFinger0Slot] = m_object->GetBoneNrFromId(BoneId::RIGHT_FINGER_0);
}

void CRagdoll2::GetLocalPelvis(float* direction, float* position)
{
    float point[3], feet[3], across[3], down[3], normal[3];
    m_particles->GetParticlePos(RagdollParticle::RightHip, point);
    m_particles->GetParticlePos(RagdollParticle::LeftHip, position);
    vsub(across, position, point);
    vadd(position, point);
    vscalar(position, 0.5f);

    m_particles->GetParticlePos(RagdollParticle::RightAnkle, point);
    m_particles->GetParticlePos(RagdollParticle::LeftAnkle, feet);
    vadd(feet, point);
    vscalar(feet, 0.5f);
    vsub(down, feet, position);
    vcross(normal, across, down);
    vpul(position, position, feet, 0.1f);
    vsub(direction, position, feet);
    direction[1] = 0.0f;
    if (normal[1] < 0.0f)
        vneg(direction);

    float blend = 1.0f;
    float length = vlen(direction);
    if (length > 20.0f)
    {
        if (length < 40.0f)
            blend = 1.0f - (length - 20.0f) * 0.05f;
        else
            blend = 0.0f;
    }

    m_object->GetLocalPoint(position);
    m_object->GetLocalVect(direction);
    vset(across, 0.0f, 0.0f, 1.0f);
    vpul(direction, direction, across, blend);
}

void CRagdoll2::ComputeParticlePositions()
{
    if (m_boneIndices[RightHandSlot] != m_object->GetBoneNrFromId(BoneId::RIGHT_HAND) ||
        m_boneIndices[LeftFootSlot] != m_object->GetBoneNrFromId(BoneId::LEFT_FOOT))
        InitIndices();

    // Build the reference pose first so distance constraints survive restoring the current pose.
    ZBone saved[ZBoneModifyBase::MaxBones];
    memcpy(saved, m_bones, m_boneCount * sizeof(ZBone));
    memcpy(m_bones, m_localBones, m_boneCount * sizeof(ZBone));
    unsigned int prim = m_object->m_pBaseGeom->Prim();
    const SBoneDefinition* definitions = g_pSysInterface->m_renderer->m_frame->GetBoneDefinitions(prim);
    ZBone* bones = m_bones;
    for (int i = 1; i != m_boneCount; ++i)
    {
        ++definitions;
        ++bones;
        const ZBone& parent = m_bones[definitions->lPrevBoneNr];
        ApplyBoneParent(bones, &parent);
    }

    ComputeParticlePositionsSub();
    m_particles->ComputeDistances();
    memcpy(m_bones, saved, m_boneCount * sizeof(ZBone));
    ComputeParticlePositionsSub();
    m_particles->InitOkX();
    m_particles->FindFaces();
    m_particles->ZeroOut(10);
    float direction[3];
    GetLocalPelvis(direction, m_initialPelvis);
}

void CRagdoll2::SetLinkMatPosByIx(int index, float* vectors,
    float* position, ZBone* bones)
{
    unsigned int value = m_object->m_pBaseGeom->Prim();
    ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
    const float* matrices = service->GetConvBones(value);
    ZBone* bone = bones + index;
    float* destination = bone->m_position;
    vcpy(destination, position);
    mcpy(bone->m_matrix, BoneConversion(matrices, index));
    mmmul(bone->m_matrix, vectors);
    m_object->GetLocalMatPos(bone->m_matrix, destination);
}

void CRagdoll2::LinkMats(int index, ZBone* bones)
{
    if (index != -1)
    {
        unsigned int value = m_object->m_pBaseGeom->Prim();
        ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
        const SBoneDefinition* link = service->GetBoneDefinitions(value) + index;
        int parentIndex = link->lPrevBoneNr;
        ZBone* bone = bones + index;
        if (parentIndex != -1)
        {
            const ZBone* parent = bones + parentIndex;
            const ZBone* local = m_localBones + index;
            mmmul(bone->m_matrix, local->m_matrix, parent->m_matrix);
            vmmul(bone->m_position, local->m_position, parent->m_matrix);
            vadd(bone->m_position, parent->m_position);
        }
    }
}

void __fastcall mrotaxis2(float cosine, float sine, float* axis, float* output)
{
    const float& x = axis[0];
    const float& y = axis[1];
    const float& z = axis[2];
    float remainder = 1.0f - cosine;

    output[6] = remainder * (axis[0] * x) + cosine;
    output[7] = remainder * (axis[0] * y) - sine * z;
    output[8] = sine * y + remainder * (axis[0] * z);
    output[3] = sine * z + remainder * (axis[0] * y);
    output[4] = remainder * (axis[1] * y) + cosine;
    output[5] = remainder * (axis[1] * z) - sine * x;
    output[0] = remainder * (axis[0] * z) - sine * y;
    output[1] = sine * x + remainder * (axis[1] * z);
    output[2] = remainder * (axis[2] * z) + cosine;
}

static inline void ParticleDirection(float* axis, const float* end, const float* start)
{
    vsub(axis, end, start);
    vnorm(axis);
}

static inline float SineFromCosine(float cosine)
{
    float square = 1.0f - cosine * cosine;
    if (square < 0.0f)
        square = 0.0f;
    return fast_sqr(square);
}

// Offsets in the parent's Z, Y, X basis. The new Z axis is already set.
enum LimbAxis { LimbZ = 0, LimbY = 3, LimbX = 6 };

static inline void CompleteBasis(M33& matrix, const M33& parent, LimbAxis cosineOffset,
    LimbAxis sineOffset, float cosine, float sine)
{
    vscalar(matrix + LimbX, parent + cosineOffset, cosine);
    vaddscalar(matrix + LimbX, parent + sineOffset, sine);
    vcross(matrix + LimbY, matrix + LimbZ, matrix + LimbX);
    vnorm(matrix + LimbY);
    vcross(matrix + LimbX, matrix + LimbY, matrix + LimbZ);
}

__forceinline void CRagdoll2::LinkIfPresent(BoneSlot slot, ZBone* bones, bool* done)
{
    if (m_boneIndices[slot] != -1)
    {
        LinkMats(m_boneIndices[slot], bones);
        done[m_boneIndices[slot]] = true;
    }
}

void CRagdoll2::HandleCalcMatsMsg(ZBone* bones)
{
    using namespace RagdollParticle;
    bool done[ZBoneModifyBase::MaxBones];
    memset(done, 0, sizeof(done));
    Particle* p = m_particles->GetParticlePtr();
    M33 upper;
    V3 axisX, axisY, axisZ, position, hip;
    M33 lower;
    V3 forward;
    M33 armBasis;
    V3 axis, base, legAxis;
    M33 rotation;
    M33 upperArmMat1, lowerArmMat1, upperArmMat2, lowerArmMat2;
    M33 thighMat1, shinMat1, thighMat2, shinMat2;
    float cosine, sine;

    vadd(position, p[RightWaist].pos, p[LeftWaist].pos);
    vscalar(position, 0.5f);
    vadd(hip, p[RightHip].pos, p[LeftHip].pos);
    vscalar(hip, 0.5f);

    vsub(axisZ, position, hip);
    vnorm(axisZ);
    ParticleDirection(axisY, p[RightHip].pos, p[LeftHip].pos);
    vcross(axisX, axisY, axisZ);
    // Both PS2 and Windows compute this second cross product.
    vcross(forward, axisY, axisZ);
    vnorm(axisX);
    vcross(axisY, axisZ, axisX);
    vcpy(lower + 6, axisX);
    vcpy(lower + 3, axisY);
    vcpy(lower, axisZ);
    SetLinkMatPosByIx(m_boneIndices[PelvisSlot], lower, hip, bones);
    done[m_boneIndices[PelvisSlot]] = true;

    vsub(axisZ, p[Neck].pos, position);
    vnorm(axisZ);
    ParticleDirection(axisY, p[RightWaist].pos, p[LeftWaist].pos);
    vcross(axisX, axisY, axisZ);
    vnorm(axisX);
    vcross(axisY, axisZ, axisX);
    vcpy(upper + 6, axisX);
    vcpy(upper + 3, axisY);
    vcpy(upper, axisZ);
    SetLinkMatPosByIx(m_boneIndices[SpineSlot], upper, position, bones);
    done[m_boneIndices[SpineSlot]] = true;
    mcpy(armBasis, upper);

    LinkIfPresent(Spine1Slot, bones, done);
    LinkIfPresent(NeckSlot, bones, done);
    LinkIfPresent(HeadSlot, bones, done);
    LinkIfPresent(LeftClavicleSlot, bones, done);
    LinkIfPresent(RightClavicleSlot, bones, done);

    ParticleDirection(upperArmMat1, p[LeftElbow].pos, p[LeftShoulder].pos);
    // Keep the Y products separate for VC6 x87 evaluation order.
    const float armY1 = armBasis[4] * upperArmMat1[1];
    cosine = -(armBasis[3] * upperArmMat1[0] + armY1 + armBasis[5] * upperArmMat1[2]);
    sine = SineFromCosine(cosine);
    CompleteBasis(upperArmMat1, armBasis, LimbX, LimbY, cosine, sine);
    SetLinkMatPosByIx(m_boneIndices[LeftUpperArmSlot], upperArmMat1, p[LeftShoulder].pos, bones);
    done[m_boneIndices[LeftUpperArmSlot]] = true;

    ParticleDirection(lowerArmMat1, p[LeftWrist].pos, p[LeftElbow].pos);
    cosine = vdot(lowerArmMat1, upperArmMat1);
    sine = -SineFromCosine(cosine);
    CompleteBasis(lowerArmMat1, upperArmMat1, LimbY, LimbZ, cosine, sine);
    vcpy(position, p[LeftElbow].pos);
    SetLinkMatPosByIx(m_boneIndices[LeftForearmSlot], lowerArmMat1, position, bones);
    done[m_boneIndices[LeftForearmSlot]] = true;

    ParticleDirection(upperArmMat2, p[RightElbow].pos, p[RightShoulder].pos);
    const float armY2 = armBasis[4] * upperArmMat2[1];
    cosine = armBasis[3] * upperArmMat2[0] + armY2 + armBasis[5] * upperArmMat2[2];
    sine = -SineFromCosine(cosine);
    CompleteBasis(upperArmMat2, armBasis, LimbX, LimbY, cosine, sine);
    SetLinkMatPosByIx(m_boneIndices[RightUpperArmSlot], upperArmMat2, p[RightShoulder].pos, bones);
    done[m_boneIndices[RightUpperArmSlot]] = true;

    ParticleDirection(lowerArmMat2, p[RightWrist].pos, p[RightElbow].pos);
    cosine = -vdot(lowerArmMat2, upperArmMat2);
    sine = -SineFromCosine(cosine);
    CompleteBasis(lowerArmMat2, upperArmMat2, LimbY, LimbZ, cosine, sine);
    SetLinkMatPosByIx(m_boneIndices[RightForearmSlot], lowerArmMat2, p[RightElbow].pos, bones);
    done[m_boneIndices[RightForearmSlot]] = true;

    vscalar(lower, -1.0f);
    vscalar(lower + 3, -1.0f);

    vcpy(base, lower);
    ParticleDirection(legAxis, p[LeftKnee].pos, p[LeftHip].pos);
    vcross(axis, base, legAxis);
    vnorm(axis);
    cosine = vdot(legAxis, base);
    sine = SineFromCosine(cosine);
    mrotaxis2(cosine, sine, axis, rotation);
    mmtmul(thighMat1, lower, rotation);
    vcpy(position, p[LeftHip].pos);
    SetLinkMatPosByIx(m_boneIndices[LeftThighSlot], thighMat1, position, bones);
    done[m_boneIndices[LeftThighSlot]] = true;

    ParticleDirection(shinMat1, p[LeftAnkle].pos, p[LeftKnee].pos);
    cosine = vdot(shinMat1, thighMat1);
    sine = SineFromCosine(cosine);
    CompleteBasis(shinMat1, thighMat1, LimbX, LimbZ, cosine, sine);
    SetLinkMatPosByIx(m_boneIndices[LeftCalfSlot], shinMat1, p[LeftKnee].pos, bones);
    done[m_boneIndices[LeftCalfSlot]] = true;

    vcpy(base, lower);
    ParticleDirection(legAxis, p[RightKnee].pos, p[RightHip].pos);
    vcross(axis, base, legAxis);
    vnorm(axis);
    cosine = vdot(legAxis, base);
    // Only the second thigh has this extra upper bound.
    if (cosine > 1.0f)
        cosine = 1.0f;
    sine = SineFromCosine(cosine);
    mrotaxis2(cosine, sine, axis, rotation);
    mmtmul(thighMat2, lower, rotation);
    vcpy(position, p[RightHip].pos);
    SetLinkMatPosByIx(m_boneIndices[RightThighSlot], thighMat2, position, bones);
    done[m_boneIndices[RightThighSlot]] = true;

    ParticleDirection(shinMat2, p[RightAnkle].pos, p[RightKnee].pos);
    cosine = vdot(shinMat2, thighMat2);
    sine = SineFromCosine(cosine);
    CompleteBasis(shinMat2, thighMat2, LimbX, LimbZ, cosine, sine);
    SetLinkMatPosByIx(m_boneIndices[RightCalfSlot], shinMat2, p[RightKnee].pos, bones);
    done[m_boneIndices[RightCalfSlot]] = true;

    unsigned int value = m_object->m_pBaseGeom->Prim();
    ZPrimControlBase* service = g_pSysInterface->m_renderer->m_frame;
    service->GetBoneDefinitions(value);
    mreset(bones->m_matrix);
    vset(bones->m_position, 0.0f, 0.0f, 0.0f);
    for (int i = 0; i < m_boneCount; ++i)
    {
        if (!done[i])
        {
            LinkMats(i, bones);
            done[i] = true;
        }
    }
}
