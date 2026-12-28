#include "shadowlist.h"
#include "engine/system/uprintf.h"
#include "engine/enginedata/ListUser.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsbase/zenvironment.h"
#include "renderbase.h"
#include "zcollisionbase.h"
#include "zprimcontrolbase.h"
#include "engine/system/sysinterface.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zstring.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsextend/ziklnkobj.h"

bool __fastcall PlaneBoxOverlap(float* normal, float distance, float* size)
{
    float vmin[3], vmax[3];
    for (int i = 0; i < 3; ++i)
    {
        if (normal[i] > 0.0f)
        {
            vmin[i] = -size[i];
            vmax[i] = size[i];
        }
        else
        {
            vmin[i] = size[i];
            vmax[i] = -size[i];
        }
    }
    if (vdot(vmin, normal) + distance > 0.0f)
        return false;
    if (vdot(vmax, normal) + distance >= 0.0f)
        return true;
    return false;
}

// All three edge directions are tested against the three box axes.
// The two vertices on an edge project to the same point on the test
// axis. Preserve the choice of endpoint and comparison order per axis.
#define TEST_EDGE_AXIS(a, b, projectedRadius) \
    do { \
        if ((a) < (b)) \
        { \
            low = (a); \
            high = (b); \
        } \
        else \
        { \
            low = (b); \
            high = (a); \
        } \
        radius = (projectedRadius); \
        if (low > radius || high < -radius) \
            return false; \
    } while (0)

#define TEST_BOX_AXIS(axis) \
    do { \
        low = high = v0[axis]; \
        if (v1[axis] < low) low = v1[axis]; \
        if (v1[axis] > high) high = v1[axis]; \
        if (v2[axis] < low) low = v2[axis]; \
        if (v2[axis] > high) high = v2[axis]; \
        if (low > size[axis] || high < -size[axis]) \
            return false; \
    } while (0)

bool __fastcall TriangleAABBOverlap(float* size, float* v0, float* v1, float* v2)
{
    float e0[3], e1[3], e2[3], normal[3];
    float p0, p1, p2, low, high, radius;
    float fex, fey, fez;
    vsub(e0, v1, v0);
    vsub(e1, v2, v1);
    vsub(e2, v0, v2);

    fex = fast_fabs(e0[0]);
    fey = fast_fabs(e0[1]);
    fez = fast_fabs(e0[2]);

    p0 = e0[2] * v0[1] - e0[1] * v0[2];
    p2 = e0[2] * v2[1] - e0[1] * v2[2];
    TEST_EDGE_AXIS(p0, p2, fez * size[1] + fey * size[2]);

    p0 = e0[0] * v0[2] - e0[2] * v0[0];
    p2 = e0[0] * v2[2] - e0[2] * v2[0];
    TEST_EDGE_AXIS(p0, p2, fez * size[0] + fex * size[2]);

    p1 = e0[1] * v1[0] - e0[0] * v1[1];
    p2 = e0[1] * v2[0] - e0[0] * v2[1];
    TEST_EDGE_AXIS(p2, p1, fey * size[0] + fex * size[1]);

    fex = fast_fabs(e1[0]);
    fey = fast_fabs(e1[1]);
    fez = fast_fabs(e1[2]);

    p0 = e1[2] * v0[1] - e1[1] * v0[2];
    p2 = e1[2] * v2[1] - e1[1] * v2[2];
    TEST_EDGE_AXIS(p0, p2, fez * size[1] + fey * size[2]);

    p0 = e1[0] * v0[2] - e1[2] * v0[0];
    p2 = e1[0] * v2[2] - e1[2] * v2[0];
    TEST_EDGE_AXIS(p0, p2, fez * size[0] + fex * size[2]);

    p0 = e1[1] * v0[0] - e1[0] * v0[1];
    p1 = e1[1] * v1[0] - e1[0] * v1[1];
    TEST_EDGE_AXIS(p0, p1, fey * size[0] + fex * size[1]);

    fex = fast_fabs(e2[0]);
    fey = fast_fabs(e2[1]);
    fez = fast_fabs(e2[2]);

    p0 = e2[2] * v0[1] - e2[1] * v0[2];
    p1 = e2[2] * v1[1] - e2[1] * v1[2];
    TEST_EDGE_AXIS(p0, p1, fez * size[1] + fey * size[2]);

    p0 = e2[0] * v0[2] - e2[2] * v0[0];
    p1 = e2[0] * v1[2] - e2[2] * v1[0];
    TEST_EDGE_AXIS(p0, p1, fez * size[0] + fex * size[2]);

    p1 = e2[1] * v1[0] - e2[0] * v1[1];
    p2 = e2[1] * v2[0] - e2[0] * v2[1];
    TEST_EDGE_AXIS(p2, p1, fey * size[0] + fex * size[1]);

    TEST_BOX_AXIS(0);
    TEST_BOX_AXIS(1);
    TEST_BOX_AXIS(2);

    vcross(normal, e0, e1);
    float d = -vdot(normal, v0);
    if (!PlaneBoxOverlap(normal, d, size))
        return false;
    return true;
}

#undef TEST_BOX_AXIS
#undef TEST_EDGE_AXIS

// SLUS 0x3128e0. Test the entry plane farthest along the ray.
// The original does not clip the parameter to a segment or reject a
// negative maximum. X precedes Y and Z when the distances tie.
bool __fastcall CheckRayAgainstAABB(float* size, float* position, float* direction)
{
    if (fast_fabs(position[0]) <= size[0] && fast_fabs(position[1]) <= size[1] &&
        fast_fabs(position[2]) <= size[2])
        return true;

    V3 t;
    vset(t, -1.0f, -1.0f, -1.0f);
    for (int i = 0; i < 3; ++i)
    {
        if (direction[i] != 0.0f)
        {
            if (direction[i] < 0.0f)
                t[i] = (size[i] - position[i]) / direction[i];
            else
                t[i] = (-size[i] - position[i]) / direction[i];
        }
    }

    if (t[0] >= t[1] && t[0] >= t[2])
    {
        if (fast_fabs(position[1] + t[0] * direction[1]) > size[1] ||
            fast_fabs(position[2] + t[0] * direction[2]) > size[2])
            return false;
    }
    else if (t[1] >= t[2])
    {
        if (fast_fabs(position[2] + t[1] * direction[2]) > size[2] ||
            fast_fabs(position[0] + t[1] * direction[0]) > size[0])
            return false;
    }
    else
    {
        if (fast_fabs(position[0] + t[2] * direction[0]) > size[0] ||
            fast_fabs(position[1] + t[2] * direction[1]) > size[1])
            return false;
    }
    return true;
}

void ZShadowListBuild::Init(void* buffer, int byteSize)
{
    m_current = static_cast<unsigned char*>(buffer) + sizeof(int);
    m_begin = static_cast<int*>(buffer);
    m_end = static_cast<unsigned char*>(buffer) + byteSize;
    m_setCount = 0;
}

void ZShadowListBuild::InitForNewLight()
{
    m_receiverCount = 0;
    m_casterCount = 0;
}

// SLUS 0x312b20 tests the caster ray against the receiver in its
// local frame. Both earlier Windows renderers use a different test.
bool ZShadowListBuild::CheckShadow(ZBaseGeom* light, float* lightCenter, ZBaseGeom* caster,
    float* casterCenter, ZBaseGeom* receiver)
{
    V3 position, direction;
    vcpy(position, casterCenter);
    receiver->GetLocalPoint(position);
    vsub(position, receiver->Cen());
    vsub(direction, casterCenter, lightCenter);
    receiver->GetLocalVect(direction);
    return CheckRayAgainstAABB(receiver->Size(), position, direction);
}

bool ZShadowListBuild::CheckShadow(ZBaseGeom* light, ZBaseGeom* caster, ZBaseGeom* receiver)
{
    float origin[3], casterCenter[3], receiverCenter[3], toCaster[3], toReceiver[3];
    vcpy(origin, light->Cen());
    vcpy(casterCenter, caster->Cen());
    vcpy(receiverCenter, receiver->Cen());
    light->GetRootPoint(origin);
    caster->GetRootPoint(casterCenter);
    receiver->GetRootPoint(receiverCenter);
    vsub(toCaster, casterCenter, origin);
    vsub(toReceiver, receiverCenter, origin);
    if (vdot(toCaster, toReceiver) < 0.0f)
        return false;
    return true;
}

void ZShadowListBuild::AddReceiver(ZBaseGeom* receiver)
{
    m_receivers[m_receiverCount] = receiver;
    int count = m_receiverCount + 1;
    m_receiverCount = count;
    if (m_receiverCount >= CandidateCapacity)
        m_receiverCount = CandidateCapacity - 1;
}

void ZShadowListBuild::AddCaster(ZBaseGeom* caster)
{
    m_casters[m_casterCount] = caster;
    int count = m_casterCount + 1;
    m_casterCount = count;
    if (m_casterCount >= CandidateCapacity)
        m_casterCount = CandidateCapacity - 1;
}

bool ZShadowListBuild::NewSetBegin(ZBaseGeom* light)
{
    unsigned char* current = m_current;
    if (current + sizeof(ShadowSetHeader) > m_end)
    {
        REH2_UPRINTF_ONCE("WARNING: Shadow buffer overflow!");
        return false;
    }
    m_set = reinterpret_cast<ShadowSetHeader*>(current);
    m_set->light = light;
    m_set->next = 0;
    m_set->casterCount = 0;
    m_current += sizeof(ShadowSetHeader);
    ++m_setCount;
    return true;
}

void ZShadowListBuild::NewSetEnd()
{
    if (m_set->casterCount == 0)
    {
        m_current -= sizeof(ShadowSetHeader);
        --m_setCount;
        return;
    }
    m_set->next = reinterpret_cast<ShadowSetHeader*>(m_current);
}

bool ZShadowListBuild::NewCasterBegin(ZBaseGeom* caster)
{
    if (m_current + sizeof(ShadowCasterHeader) > m_end)
    {
        REH2_UPRINTF_ONCE("WARNING: Shadow buffer overflow!");
        return false;
    }
    ++m_set->casterCount;
    m_caster = reinterpret_cast<ShadowCasterHeader*>(m_current);
    m_caster->caster = caster;
    m_caster->receiverCount = 0;
    m_current += sizeof(ShadowCasterHeader);
    m_receiverBase = reinterpret_cast<ZBaseGeom**>(m_current);
    return true;
}

void ZShadowListBuild::NewCasterEnd()
{
    if (m_caster->receiverCount == 0)
    {
        m_current -= sizeof(ShadowCasterHeader);
        --m_set->casterCount;
    }
}

void ZShadowListBuild::RegisterReceiver(ZBaseGeom* receiver)
{
    if (m_current < m_end)
    {
        m_receiverBase[m_caster->receiverCount] = receiver;
        ++m_caster->receiverCount;
        m_current += sizeof(receiver);
    }
}

void ZShadowListBuild::Compile()
{
    *m_begin = m_setCount;
}

static inline bool IsShadowReceiverCandidate(const ZBaseGeom* geom)
{
    return (geom->Control() & BaseGeomControl::ShadowReceiverMask) == BaseGeomControl::ShadowReceiverMask;
}

// Project the caster endpoints away from the light. The copies become
// two corners in receiver space. Keep the pre-copy operands distinct.
// A function here changes VC6's scalar vnorm and vadd inlining.
#define PROJECT_SHADOW_END(projected, end, caster, origin, dir) \
    do { \
        vsub(dir, caster, origin); \
        vnorm(dir); \
        vscalar(dir, 1000.0f); \
        vadd(projected, end, dir); \
    } while (0)

void ZShadowListBuild::ProcessLight(CListUser* lists, ZBaseGeom* light)
{
    if (!light->DrawId())
    {
        light->Name();
        return;
    }
    ZLIGHT* source = static_cast<ZLIGHT*>(light->GetGeom());
    unsigned int mode = g_pSysInterface->m_shadowDetail;
    if ((source->LightCon() & (ZLIGHT::Disabled | ZLIGHT::Effect)) ||
        !(light->Control() & BaseGeomControl::CastShadows) || !light->ListId())
        return;

    unsigned int count;
    unsigned int* entries = lists->UnfoldList(&count, light->ListId());
    InitForNewLight();
    for (unsigned int i = 0; i < count; ++i)
    {
        ZBaseGeom* geom = CListUser::Member(entries[i]);
        if ((geom->Control() & BaseGeomControl::CastShadows) && geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            if (mode != 1 || !geom->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID) ||
                !static_cast<ZCTRLIKLNKOBJ*>(geom->GetGeom())->GetController())
                AddCaster(geom);
        }
        if (IsShadowReceiverCandidate(geom) && m_draw->ValidateReceiver(geom))
            AddReceiver(geom);
    }
    if (!NewSetBegin(light))
        return;

    float origin[3];
    origin[0] = origin[1] = origin[2] = 0.0f;
    light->GetRootPoint(origin);
    for (int j = 0; j < m_casterCount; ++j)
    {
        ZBaseGeom* caster = m_casters[j];
        if (!m_draw->ValidateCaster(caster))
            continue;

        float casterBottom[3], casterTop[3], center[3];
        vcpy(casterBottom, caster->Cen());
        casterBottom[1] -= caster->Size()[1];
        caster->GetRootPoint(casterBottom);
        vcpy(casterTop, caster->Cen());
        casterTop[1] += caster->Size()[1];
        caster->GetRootPoint(casterTop);
        vcpy(center, caster->Cen());
        caster->GetRootPoint(center);
        if (!NewCasterBegin(caster))
            continue;

        for (int k = 0; k < m_receiverCount; ++k)
        {
            ZBaseGeom* receiver = m_receivers[k];
            float v0[3], v1[3], v2[3], v3[3], dir[3], size[3];
            vcpy(v0, casterBottom);
            vcpy(v1, casterTop);
            PROJECT_SHADOW_END(v3, v0, casterBottom, origin, dir);
            PROJECT_SHADOW_END(v2, v1, casterTop, origin, dir);

            receiver->GetLocalPoint(v0);
            receiver->GetLocalPoint(v1);
            receiver->GetLocalPoint(v2);
            receiver->GetLocalPoint(v3);
            vsub(v0, receiver->Cen());
            vsub(v1, receiver->Cen());
            vsub(v2, receiver->Cen());
            vsub(v3, receiver->Cen());
            receiver->GetSize(size);
            vscalar(size, 1.2f);
            if (TriangleAABBOverlap(size, v0, v1, v2) || TriangleAABBOverlap(size, v0, v2, v3))
                RegisterReceiver(receiver);
        }
        NewCasterEnd();
    }
    NewSetEnd();
}

#undef PROJECT_SHADOW_END

void ZShadowListBuild::ProcessEnvironment()
{
    ZBaseGeom* casters[ZDrawBaseGeoms::MaxShadowCasters];
    unsigned int count = m_draw->GetShadowCasters(casters);
    for (unsigned int i = 0; i != count; ++i)
    {
        ZBaseGeom* caster = casters[i];
        float center[3], size[3];
        caster->GetCen(center);
        caster->GetRootPoint(center);
        caster->GetSize(size);
        if (!(caster->Control() & BaseGeomControl::InDrawSet))
            continue;
        ZBaseGeom* parent = caster->GetDynamicParent();
        if (!parent)
            continue;
        SBaseGeomRoomList* rooms = parent->GetRoomList();
        if (!rooms)
            continue;
        ZROOM* first = rooms->GetRoomNr(0);
        if (!first)
        {
            (char*)caster->CalcTotalName(true);
            continue;
        }
        ZBaseGeom* environment = first->GetEnvironment();
        if (!environment)
            continue;
        ZBaseGeom* light = static_cast<ZENVIRONMENT*>(environment->GetGeom())->m_characterShadow->m_pBaseGeom;
        if (!light->DrawId())
        {
            light->Name();
            return;
        }
        int n = rooms->Count();
        for (int j = 0; j < n; ++j)
        {
            ZROOM* room = parent->GetRoomList()->GetRoomNr(j);
            if (!(light->Control() & BaseGeomControl::CastShadows) || !NewSetBegin(light))
                continue;
            if (NewCasterBegin(caster))
            {
                float matrix[9], dir[3], extent[3], pos[3], delta[3];
                light->GetMat(matrix);
                vcpy(extent, size);
                vcpy(dir, light->Mat());
                extent[2] = extent[2] / fast_fabs(dir[1]) * 1.1f;
                vscalar(delta, dir, extent[2] - 50.0f);
                vadd(pos, center, delta);
                room->GetLocalMatPos(matrix, pos);
                ZBaseGeom* geoms[1000];
                unsigned int hits = g_pSysInterface->m_renderer->m_collision->GetGeomsInBoxLocal(
                    geoms, geoms + 1000, room, GT_StdObjs, matrix, pos, extent, -1, true, false, true);
                for (unsigned int k = 0; k < hits; ++k)
                {
                    ZBaseGeom* receiver = geoms[k];
                    if (IsShadowReceiverCandidate(receiver) && m_draw->ValidateReceiver(receiver))
                        RegisterReceiver(receiver);
                }
                NewCasterEnd();
            }
            NewSetEnd();
        }
    }
}

void ZShadowListUser::Init(void* buffer)
{
    m_begin = static_cast<int*>(buffer);
    m_current = static_cast<unsigned char*>(buffer) + sizeof(int);
}

int ZShadowListUser::GetNumSets()
{
    return *m_begin;
}

ShadowSetHeader* ZShadowListUser::GetSetHeader()
{
    ShadowSetHeader* result = reinterpret_cast<ShadowSetHeader*>(m_current);
    m_current += sizeof(ShadowSetHeader);
    return result;
}

ShadowCasterHeader* ZShadowListUser::GetCasterHeader()
{
    ShadowCasterHeader* result = reinterpret_cast<ShadowCasterHeader*>(m_current);
    m_current += sizeof(ShadowCasterHeader);
    return result;
}

ZBaseGeom* ZShadowListUser::GetReceiver()
{
    ZBaseGeom* result = *reinterpret_cast<ZBaseGeom**>(m_current);
    m_current += sizeof(result);
    return result;
}

ZBaseGeom** ZShadowListUser::GetReceiverBase(int count)
{
    ZBaseGeom** result = reinterpret_cast<ZBaseGeom**>(m_current);
    m_current += count * sizeof(*result);
    return result;
}
