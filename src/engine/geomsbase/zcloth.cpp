#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/geomsextend/zplayer.h"
#include "zcloth.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/_wintel/sysinterfacewintel.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/smoothstep.h"
#include "engine/zstdlib/collisionmath_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/ccom.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/geomsbase/zstdobj.h"

__declspec(dllexport) ZGEOMCLASSINFO ZCloth_ClassInfo("ZCloth", sizeof(ZCloth), "ZSTDOBJ", ZCloth::TypeID, 0, 0,
    ZGEOMAllocator<ZCloth>::AllocOne);

ZCloth::ZCloth(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
}

ZCloth::~ZCloth()
{
    delete[] m_indices;
    delete[] m_obstacleList;
    delete[] m_planes;
}

bool ZCloth::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_groundRef;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_groundParent);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_obstacles);
    *save << m_indexCount;
    *save << m_planeCount;
    save->Add(m_indices, m_indexCount * sizeof(unsigned short));
    return true;
}

bool ZCloth::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    unsigned int ref;
    *load >> m_groundRef;
    *load >> ref;
    m_groundParent = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    *load >> ref;
    m_obstacles = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_indexCount;
    *load >> m_planeCount;
    m_indices = new unsigned short[m_indexCount];
    load->Get(m_indices, m_indexCount * sizeof(unsigned short));
    return true;
}

void ZCloth::Load2()
{
    ZGEOM::Load2();
    Initialize(false);
}

void ZCloth::ClassInit()
{
    Initialize(true);
}

void ZCloth::Initialize(bool first)
{
    vset(m_previousCenter, 0.0f, 0.0f, 0.0f);
    for (unsigned int i = 0; i < m_pointCount; ++i)
    {
        m_mass[i] = 1.0f;
        m_inverseMass[i] = 1.0f / m_mass[i];
    }

    REFTAB indices(32, 0);
    for (i = 0; i < m_pointCount; ++i)
    {
        float point[3], local[3];
        vcpy(point, m_vertices + i * 3);
        GetRootPoint(point);
        for (unsigned int j = 0; j < m_anchorCount; ++j)
        {
            ZGEOM* pin = m_anchorBoxes[j];
            vcpy(local, point);
            pin->GetLocalPoint(local);
            if (pin->CheckPointInside(local, 0.0f))
            {
                m_mass[i] = 1.0e31f;
                m_inverseMass[i] = 0.0f;
            }
        }
        for (j = 0; j < m_attachCount; ++j)
        {
            ZGEOM* region = m_attachBoxes[j];
            vcpy(local, point);
            region->GetLocalPoint(local);
            if (region->CheckPointInside(local, 0.0f))
            {
                float* vertex = m_vertices + i * 3;
                bool add = true;
                int k;
                for (k = 0; k < int(indices.Count()); ++k)
                {
                    float* other = m_vertices + indices.GetRefNr(k) * 3;
                    if (fast_fabs(vertex[0] - other[0]) < 0.1 &&
                        fast_fabs(vertex[1] - other[1]) < 0.1 &&
                        fast_fabs(vertex[2] - other[2]) < 0.1)
                    {
                        add = false;
                        break;
                    }
                }
                if (add)
                    indices.Add(i);
            }
        }
    }
    for (i = 0; i < m_constraintCount; ++i)
    {
        ClothConstraint* c = m_constraints + i;
        unsigned short a = c->first;
        unsigned short b = c->second;
        m_constraints[i].weight = m_mass[b] / (m_mass[a] + m_mass[b]);
    }
    m_active = 0;
    unsigned int original = m_pBaseGeom->Prim();
    m_originalPrim = original;
    if (first)
    {
        m_indices = new unsigned short[indices.Count()];
        m_indexCount = indices.Count();
        for (int n = 0; n < int(indices.Count()); ++n)
            m_indices[n] = static_cast<unsigned short>(indices.GetRefNr(n));
        indices.Clear();
        CCom* com = g_pSysInterface->m_engine->GetSceneCom();
        int ref = 0;
        com->GetVal("HitmanGround", &ref);
        m_groundRef = ref;
        if (ref)
            m_groundParent = g_pSysInterface->m_engine->GeomRefToPtr(ref)->Parent();
        m_obstacles = static_cast<ZGROUP*>(
            static_cast<ZGROUP*>(Parent())->FindGeom("ClothColi*", 0));
        if (m_obstacles)
        {
            for (ZBaseGeom* geom = m_obstacles->m_first; geom; geom = geom->Next)
                if (geom->m_pExtraGeom != this && geom->m_pExtraGeom->IsDerivedFrom(ZSTDOBJ::TypeID))
                    ++m_planeCount;
        }
    }
    m_planes = new ClothPlane[m_planeCount];
    m_lastStep = -1.0f;
    delete[] m_anchorBoxes;
    delete[] m_attachBoxes;
}

inline void ZCloth::ResetPoints(float* points)
{
    for (unsigned int i = 0; i < m_pointCount; ++i)
    {
        vcpy(points + i * 3, m_vertices + i * 3);
        vcpy(points + (i + m_pointCount) * 3, m_vertices + i * 3);
    }
}

inline void ZCloth::ApplyConstraints(float* points)
{
    ClothConstraint* constraint = m_constraints;
    for (unsigned int i = 0; i < m_constraintCount; ++constraint, ++i)
        HandleConstraint(constraint, points);
}

inline void ZCloth::CopyPointPairs(float* points)
{
    for (unsigned int i = 0; i < m_pairCount; ++i)
    {
        unsigned int source = m_pairs[i++];
        unsigned int dest = m_pairs[i];
        points[dest * 3] = points[source * 3];
        points[dest * 3 + 1] = points[source * 3 + 1];
        points[dest * 3 + 2] = points[source * 3 + 2];
    }
}

void ZCloth::PrepareCloth(unsigned int index, float* gravity)
{
    float* points = m_states[index].points;
    ResetPoints(points);
    for (int step = 0; step != 20; ++step)
    {
        ApplyGravity(points, gravity, 0, g_pSysInterface->m_frameDelta);
        ApplyWind(points);
        for (unsigned int j = 0; j < m_iterations; ++j)
        {
            ApplyConstraints(points);
            for (unsigned int i = 0; i < m_pointCount; ++i)
            {
                if (m_inverseMass[i] == 0.0f)
                    vcpy(points + i * 3, m_vertices + i * 3);
            }
        }
        CollidePlanes();
        CopyPointPairs(points);
    }
}

// The five consecutive counts follow the fixup flag and last cleanup time.
// Grouping these words as a record is inferred.
struct ClothCounts
{
    unsigned int subPrims, points, constraints, pairs, triangles;
};

void ZCloth::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    REFTAB32 anchorBoxes, attachBoxes, collisionPlanes;
    block->Get(&m_stateCount, 1);
    if (m_stateCount < 1)
        m_stateCount = 1;
    block->Get(&m_iterations, 1);
    if (m_iterations < 1)
        m_iterations = 1;
    block->Get(&m_windMode, 1);
    block->Get(&m_wind[0], 1);
    block->Get(&m_wind[1], 1);
    block->Get(&m_wind[2], 1);
    block->Get(&m_collisionMode, 1);
    block->Get(&anchorBoxes);
    block->Get(&attachBoxes);
    unsigned int attachRef;
    block->Get(&attachRef, 1);
    m_attachGeom = g_pSysInterface->m_engine->GeomRefToPtr(attachRef);
    block->Get(&collisionPlanes);
    block->Get(&m_elasticity, 1);
    m_gravity = 1500.0f;
    if (block->GetType() == DataTag::Float)
        block->Get(&m_gravity, 1);
    int prim;
    block->Get(&prim, 1);
    unsigned char* cursor = static_cast<unsigned char*>(
        g_pSysInterface->m_renderer->m_frame->GetPrimData(prim));
    m_data = cursor;
    bool fixup = false;
    if (!cursor[0])
    {
        cursor[0] = 1;
        fixup = true;
    }
    cursor += 4;
    m_lastCleanup = reinterpret_cast<float*>(cursor);
    cursor += 4;
    const ClothCounts* counts = reinterpret_cast<const ClothCounts*>(cursor);
    m_subPrimCount = counts->subPrims;
    m_pointCount = counts->points;
    m_constraintCount = counts->constraints;
    m_pairCount = counts->pairs;
    m_triangleCount = counts->triangles;
    cursor += sizeof(ClothCounts);
    m_subPrims = reinterpret_cast<ClothRegion*>(cursor);
    cursor += m_subPrimCount * sizeof(ClothRegion);
    m_vertices = reinterpret_cast<float*>(cursor);
    cursor += m_pointCount * 3 * sizeof(float);
    m_mass = reinterpret_cast<float*>(cursor);
    cursor += m_pointCount * sizeof(float);
    m_inverseMass = reinterpret_cast<float*>(cursor);
    cursor += m_pointCount * sizeof(float);
    m_constraints = reinterpret_cast<ClothConstraint*>(cursor);
    cursor += m_constraintCount * sizeof(ClothConstraint);
    m_pairs = reinterpret_cast<unsigned short*>(cursor);
    cursor += m_pairCount * sizeof(unsigned short);
    m_triangles = reinterpret_cast<unsigned short*>(cursor);
    cursor += m_triangleCount * 3 * sizeof(unsigned short);
    m_states = reinterpret_cast<ClothState*>(cursor);
    cursor += m_stateCount * sizeof(ClothState);
    if (fixup)
    {
        for (unsigned int i = 0; i < m_stateCount; ++i)
        {
            float* data = reinterpret_cast<float*>(cursor + m_states[i].offset);
            m_states[i].points = data;
        }
    }

    m_anchorCount = anchorBoxes.Count();
    m_anchorBoxes = new ZGEOM*[m_anchorCount];
    for (unsigned int j = 0; j < m_anchorCount; ++j)
        m_anchorBoxes[j] = g_pSysInterface->m_engine->GeomRefToPtr(anchorBoxes.GetRefNr(j));
    m_attachCount = attachBoxes.Count();
    m_attachBoxes = new ZGEOM*[m_attachCount];
    for (j = 0; j < m_attachCount; ++j)
        m_attachBoxes[j] = g_pSysInterface->m_engine->GeomRefToPtr(attachBoxes.GetRefNr(j));
    m_obstacleCount = collisionPlanes.Count();
    m_planeCount = m_obstacleCount;
    m_obstacleList = new ZBaseGeom*[m_obstacleCount];
    for (j = 0; j < m_obstacleCount; ++j)
        m_obstacleList[j] = g_pSysInterface->m_engine->GeomRefToBasePtr(collisionPlanes.GetRefNr(j));
    block->NextBlock();
}

void ZCloth::HandleConstraint(ClothConstraint* constraint, float* positions)
{
    float* first = positions + constraint->first * 3;
    float* second = positions + constraint->second * 3;
    float delta[3];
    delta[0] = second[0] - first[0];
    delta[1] = second[1] - first[1];
    delta[2] = second[2] - first[2];
    float scale = (1.0f - constraint->twiceLengthSquared /
        (vlen2(delta) + constraint->lengthSquared)) * m_elasticity;
    float weight = scale * constraint->weight;
    first[0] += weight * delta[0];
    first[1] += weight * delta[1];
    first[2] += weight * delta[2];
    weight -= scale;
    second[0] += weight * delta[0];
    second[1] += weight * delta[1];
    second[2] += weight * delta[2];
}

static inline void SubtractWind(float* point, const float* normal)
{
    point[0] -= normal[0];
    point[1] -= normal[1];
    point[2] -= normal[2];
}

// Both passes use (p1 - p2) cross (p0 - p1). VC6 keeps these scalar
// edges in the caller. An inline helper changes the final x87 wind scale.
#define REH2_CLOTH_FACE_NORMAL(N, P0, P1, P2) \
    do \
    { \
        V3 a, b; \
        a[0] = (P0)[0] - (P1)[0]; \
        a[1] = (P0)[1] - (P1)[1]; \
        a[2] = (P0)[2] - (P1)[2]; \
        b[0] = (P1)[0] - (P2)[0]; \
        b[1] = (P1)[1] - (P2)[1]; \
        b[2] = (P1)[2] - (P2)[2]; \
        (N)[0] = a[2] * b[1] - a[1] * b[2]; \
        (N)[1] = a[0] * b[2] - a[2] * b[0]; \
        (N)[2] = a[1] * b[0] - a[0] * b[1]; \
    } while (0)

inline void ZCloth::HandleTension(ClothTensionConstraint*) {}

void ZCloth::ApplyWind(float* points)
{
    V3 wind;
    if (m_windMode == NoWind)
        return;
    switch (m_windMode)
    {
    case StaticWind:
    case MovementBasedWind:
        vcpy(wind, m_wind);
        break;
    case PerlinWind:
        {
            V3 position = {0, 0, 0};
            GetRootPoint(position);
            vscalar(position, 0.0001f);
            float angle = PerlinNoise(position) * 4.0f * 3.14159265f;
            position[0] += 1000.0f;
            position[1] += 1000.0f;
            position[2] += 1000.0f;
            V3 angles;
            vset(angles, 0.0f, angle, 0.0f);
            // The procedural path on Windows and EE rotates the local wind
            // buffer before any explicit write to it.
            vrot(wind, angles);
            wind[1] = m_wind[1];
            vscalar(wind, 0.25f);
        }
        break;
    }
    unsigned short* triangle = m_triangles;
    GetLocalVect(wind);
    for (unsigned int i = 0; i < m_triangleCount; triangle += 3, ++i)
    {
        unsigned int i0 = triangle[0];
        unsigned int i1 = triangle[1];
        unsigned int i2 = triangle[2];
        float* p0 = points + i0 * 3;
        float* p1 = points + i1 * 3;
        float* p2 = points + i2 * 3;
        V3 normal;
        REH2_CLOTH_FACE_NORMAL(normal, p0, p1, p2);
        vnorm(normal);
        float strength = vdot(wind, normal);
        normal[0] *= strength;
        normal[1] *= strength;
        normal[2] *= strength;
        if (SignedFloatBits(m_inverseMass[i0]))
            SubtractWind(p0, normal);
        if (SignedFloatBits(m_inverseMass[i1]))
            SubtractWind(p1, normal);
        if (SignedFloatBits(m_inverseMass[i2]))
            SubtractWind(p2, normal);
    }
}

void ZCloth::ApplyGravity(float* points, float* gravity, float* offset, float step)
{
    const int maxStepRatio = 0x40a00000;  // 5.0f
    const int minStepRatio = 0x3e4ccccd;  // 0.2f
    float ratio = 1.0f;
    if (SignedFloatBits(m_lastStep) > 0)
        ratio = step / m_lastStep;
    m_lastStep = step;
    if (SignedFloatBits(ratio) > maxStepRatio)
        ratio = 5.0f;
    else if (SignedFloatBits(ratio) < minStepRatio)
        ratio = 0.2f;
    float acceleration[3];
    vscalar(acceleration, gravity, m_gravity * 0.0004f);
    if (offset)
        vsub(acceleration, offset);
    float damping = ratio * 0.99f;
    unsigned int stride = m_pointCount * 3;
    for (unsigned int i = 0; i < m_pointCount; points += 3, ++i)
    {
        if (SignedFloatBits(m_inverseMass[i]))
        {
            float* previous = points + stride;
            float delta[3];
            delta[0] = points[0] - previous[0];
            delta[1] = points[1] - previous[1];
            delta[2] = points[2] - previous[2];
            vcpy(previous, points);
            // In the Windows x87 sequence only Z adds acceleration before position.
            float x = points[0] + damping * delta[0];
            points[0] = x + acceleration[0];
            float y = points[1] + damping * delta[1];
            points[1] = y + acceleration[1];
            float z = acceleration[2] + damping * delta[2];
            points[2] += z;
        }
    }
}

void ZCloth::OwnerDraw(ZBaseGeom*, unsigned int, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position, const void* data)
{
    unsigned int list = m_pBaseGeom->ListId();
    float local[9];
    vcpy(local + 6, matrix);
    vcpy(local + 3, matrix + 3);
    vcpy(local, matrix + 6);
    DrawIt(render, camera, local, position, data);
    m_pBaseGeom->SetListId(list);
}

void ZCloth::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    DrawIt(render, camera, matrix, position, 0);
}

// Provisional names for the repeated Windows list and indexed draw paths.
inline void ZCloth::SetClothList(const void* data)
{
    if (data)
    {
        m_pBaseGeom->SetListId(reinterpret_cast<unsigned int>(data));
        m_pBaseGeom->SetListOwnerDraw(true);
    }
    else
        m_pBaseGeom->SetUpdateLight(true);
}

inline void ZCloth::DrawClothIndices(ZRender* render, float* points, const float* matrix, const float* position)
{
    if (m_attachGeom)
    {
        for (unsigned int i = 0; i < m_indexCount; ++i)
        {
            float offset[3], local[9];
            vmmul(offset, points + 3 * m_indices[i], matrix);
            vadd(offset, position);
            mreset(local);
            render->DrawBaseGeom(m_attachGeom->m_pBaseGeom, local, offset);
        }
    }
}

// Provisional Windows helper. The triangle reads use byte displacements
// -4, -2 and 0 from the advancing offset of the third 16-bit index.
static inline unsigned int ClothVertexOffset(const unsigned char* base, unsigned int last, int corner)
{
    return reinterpret_cast<const unsigned short*>(base + last)[corner - 2] * 3;
}

void ZCloth::DrawIt(ZRender* render, ZCAMERA* camera, const float* matrix,
    const float* position, const void* data)
{
    unsigned int i, j;
    if (m_pointCount)
    {
        if (!camera)
        {
            if (!m_active)
            {
                render->DrawBaseGeom(m_pBaseGeom, matrix, position);
                return;
            }
            float* points = m_active->points;
            render->DrawBaseGeom(m_pBaseGeom, matrix, position);
            DrawClothIndices(render, points, matrix, position);
            return;
        }
        float gravity[3];
        vset(gravity, 0.0f, -1.0f, 0.0f);
        camera->GetLocalVect(gravity);
        vmtmul(gravity, matrix);
        if (g_pSysInterface->m_currentRender->m_cutSequenceCount)
        {
            ZPlayer* ground = static_cast<ZPlayer*>(g_pSysInterface->m_engine->GeomRefToPtr(m_groundRef));
            if (ground && (ground->m_flags & MoveDead))
            {
                vset(gravity, 0.0f, -1.0f, 0.0f);
                GetLocalVect(gravity);
            }
        }
        if (!m_active)
        {
            if (int(*m_lastCleanup * 1024.0f) <= g_pSysInterface->m_preFrameTime.secs)
            {
                for (i = 0; i < m_stateCount; ++i)
                {
                    ClothState* state = m_states + i;
                    ZCloth* previous = state->owner;
                    if (previous && int(m_states[i].lastFrame * 1024.0f) < g_pSysInterface->m_preFrameTime.secs)
                    {
                        previous->m_active = 0;
                        m_states[i].owner = 0;
                    }
                }
                *m_lastCleanup = g_pSysInterface->m_frameTime.secs * (1.0f / 1024.0f);
            }
            for (unsigned int k = 0; k < m_stateCount; ++k)
            {
                if (!m_states[k].owner)
                {
                    m_active = m_states + k;
                    m_active->owner = this;
                    m_active->lastFrame = g_pSysInterface->m_frameTime.secs * (1.0f / 1024.0f);
                    PrepareCloth(k, gravity);
                    if (m_pBaseGeom->Prim() != m_originalPrim)
                    {
                        m_pBaseGeom->SetPrim(m_originalPrim);
                        m_pBaseGeom->SetUpdateLight(true);
                    }
                    SetClothList(data);
                    render->DrawBaseGeom(m_pBaseGeom, matrix, position);
                    return;
                }
            }
        }
        if (!m_active)
        {
            if (m_pBaseGeom->Prim() != m_originalPrim)
            {
                m_pBaseGeom->SetPrim(m_originalPrim);
                SetClothList(data);
            }
            render->DrawBaseGeom(m_pBaseGeom, matrix, position);
            return;
        }
        m_active->lastFrame = g_pSysInterface->m_frameTime.secs * (1.0f / 1024.0f);
        float rootMatrix[9], center[3], size[3];
        mreset(rootMatrix);
        vcpy(center, m_pBaseGeom->Cen());
        vmmul(center, matrix);
        vadd(center, position);
        size[2] = size[1] = size[0] = m_pBaseGeom->GetRadius();
        camera->GetRootMatPos(rootMatrix, center);
        if (m_previousCenter[0] == 0.0f && m_previousCenter[1] == 0.0f &&
            m_previousCenter[2] == 0.0f)
            vcpy(m_previousCenter, center);
        float offset[3];
        vsub(offset, center, m_previousCenter);
        vcpy(m_previousCenter, center);
        camera->GetLocalVect(offset);
        vmtmul(offset, matrix);
        float d2 = vlen2(offset);
        if (d2 > 10000.0f)
        {
            vset(offset, 0.0f, 0.0f, 0.0f);
            float* points = m_active->points;
            ResetPoints(points);
        }
        else if (d2 > 225.0f)
            vscalar(offset, 1.0f / fast_sqr(d2));
        else
            vscalar(offset, 1.0f / 15.0f);

        if (m_windMode == MovementBasedWind)
            vscalar(m_wind, offset, 0.125f);
        float* points = m_active->points;
        if (m_windMode != MovementBasedWind)
            ApplyGravity(points, gravity, offset, g_pSysInterface->m_frameDelta);
        else
            ApplyGravity(points, gravity, 0, g_pSysInterface->m_frameDelta);
        ApplyWind(points);
        for (unsigned int step = 0; step < m_iterations; ++step)
        {
            ApplyConstraints(points);
            float* vertex = m_vertices;
            float* mass = m_inverseMass;
            float* point = points;
            for (j = 0; j < m_pointCount; point += 3, vertex += 3, ++j)
            {
                if (!*reinterpret_cast<int*>(mass++))
                    vcpy(point, vertex);
            }
        }
        switch (m_collisionMode)
        {
        case HitmanCollision:
            HandleObstacle(m_groundParent, 30.0f);
            break;
        case AllCollision:
            {
                ZBaseGeom* geoms[4];
                unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
                    geoms, geoms + 4, GT_StdObjs, rootMatrix, center, size,
                        GeomCollision::Shot, false, true, true);
                for (unsigned int k = 0; k < count; ++k)
                    if (geoms[k]->IsDerivedFrom(ZSTDOBJ::TypeID))
                        HandleObstacle(geoms[k]->m_pExtraGeom, 30.0f);
            }
            break;
        }
        CollidePlanes();
        CopyPointPairs(points);

        unsigned int prim = m_active->prim;
        unsigned int bytes = m_pointCount * 3 * sizeof(float);
        float* normals = static_cast<float*>(_alloca(bytes));
        memset(normals, 0, bytes);
        j = 0;
        if (j < m_triangleCount * 3)
        {
            V3 normal;
            // Windows saves three pointers to the same face normal for the
            // vadd calls before starting the byte cursor on the last index.
            const float* normal0 = normal, *normal1 = normal, *normal2 = normal;
            unsigned int indexOffset = 2 * sizeof(unsigned short);
            do
            {
                const unsigned char* base = reinterpret_cast<const unsigned char*>(m_triangles);
                unsigned int i0 = ClothVertexOffset(base, indexOffset, 0);
                unsigned int i1 = ClothVertexOffset(base, indexOffset, 1);
                unsigned int i2 = ClothVertexOffset(base, indexOffset, 2);
                float* p0 = points + i0;
                float* p1 = points + i1;
                float* p2 = points + i2;
                REH2_CLOTH_FACE_NORMAL(normal, p0, p1, p2);
                vadd(normals + i0, normal0);
                vadd(normals + i1, normal1);
                vadd(normals + i2, normal2);
                j += 3;
                indexOffset += 3 * sizeof(unsigned short);
            } while (j < m_triangleCount * 3);
        }
        for (i = 0; i < m_pointCount * 3; i += 3)
            vnorm(normals + i);
        for (i = 0; i < m_subPrimCount; ++i)
        {
            g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
                prim, ZPrimControlBase::PositionData, m_active->points + m_subPrims[i].offset,
                m_subPrims[i].count);
            g_pSysInterface->m_renderer->m_frame->SetPrimExtraData(
                prim, ZPrimControlBase::NormalData, normals + m_subPrims[i].offset,
                m_subPrims[i].count);
            prim = g_pSysInterface->m_renderer->m_frame->GetSubPrim(prim, 1);
        }
        prim = m_active->prim;
        if (m_pBaseGeom->Prim() != prim)
            m_pBaseGeom->SetPrim(prim);
        SetClothList(data);
        render->DrawBaseGeom(m_pBaseGeom, matrix, position);
        DrawClothIndices(render, points, matrix, position);
        return;
    }
    render->DrawBaseGeom(m_pBaseGeom, matrix, position);
}

#undef REH2_CLOTH_FACE_NORMAL

void ZCloth::HandleObstacle(ZGEOM* obstacle, float radius)
{
    if (!obstacle)
        return;
    float matrix[9], position[3], local[9], origin[3];
    obstacle->GetRootTM(matrix, position);
    GetRootTM(local, origin);
    float distance = m_pBaseGeom->GetRadius();
    distance += radius;
    vsub(position, origin);
    float d2 = position[0] * position[0] + position[2] * position[2];
    float max2 = distance * distance;
    if (SignedFloatBits(d2) > SignedFloatBits(max2))
        return;
    vmtmul(position, local);
    mmtmul(matrix, local);
    CollideWithTris(matrix, position, radius);
}

#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsbase\\zcloth.cpp"

static void __fastcall RandomUnitVector(float* vector)
{
    RandomUnitVectorInline(vector, REH2_SOURCE_FILE, 881, false);
}

static bool __fastcall DistPointLineVar2(float* point, float* a, float* b, float& t, float& radius,
    float& distance, float* normal)
{
    ClosestLineNormal(point, a, b, t, normal, true);
    float d2 = vlen2(normal);
    float r2 = radius * radius;
    if (SignedFloatBits(d2) > SignedFloatBits(r2))
        return false;
    distance = fast_sqr(d2);
    if (SignedFloatBits(distance) > SignedFloatBits(0.000001f))
        vscalar(normal, 1.0f / distance);
    else
        RandomUnitVector(normal);
    return true;
}

void ZCloth::CollideWithTris(float* matrix, float* position, float radius)
{
    float axis[3], segment[2][3], normal[3];
    float t, r, distance;
    vscalar(axis, matrix + 3, 180.0f);
    vcpy(segment[1], position);
    vaddscalar(segment[1], matrix + 3, radius + 5.0f);
    vadd(segment[0], position, axis);
    vaddscalar(segment[0], matrix + 3, -radius);
    float* points = m_active->points;
    for (unsigned int i = 0; i < m_pointCount; ++i)
    {
        r = radius;
        if (DistPointLineVar2(points + i * 3, segment[0], segment[1], t, r, distance, normal))
            vaddscalar(points + i * 3, normal, radius - distance);
    }
}

unsigned int permutationTable[514];
float gradientTable3d[514][3];
bool initialized;

void __fastcall generateLookupTables()
{
    unsigned int i;
    for (i = 0; i < 256; ++i)
    {
        permutationTable[i] = i;
        for (int j = 0; j < 3; ++j)
            gradientTable3d[i][j] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 1451);
        vnorm(gradientTable3d[i]);
    }
    for (i = 0; i < 256; ++i)
    {
        unsigned int index = rand() & 255;
        unsigned int value = permutationTable[i];
        permutationTable[i] = permutationTable[index];
        permutationTable[index] = value;
    }
    for (i = 0; i < 258; ++i)
        permutationTable[256 + i] = permutationTable[i];
    for (i = 0; i < 258; ++i)
        for (int j = 0; j < 3; ++j)
            gradientTable3d[256 + i][j] = gradientTable3d[i][j];
    initialized = true;
}

static inline float InterpolateNoise(float t, float a, float b)
{
    return a + t * (b - a);
}

static inline float GradientDot(unsigned int index, float x, float y, float z)
{
    const float* g = gradientTable3d[index];
    float dz = z * g[2];
    return x * g[0] + y * g[1] + dz;
}

float __fastcall noise3d(float* position)
{
    if (!initialized)
        generateLookupTables();

    float t = position[0] + 4096.0f;
    int x0 = int(t) & 255;
    int x1 = (x0 + 1) & 255;
    float rx0 = t - int(t);
    float rx1 = rx0 - 1.0f;
    t = position[1] + 4096.0f;
    int y0 = int(t) & 255;
    int y1 = (y0 + 1) & 255;
    float ry0 = t - int(t);
    float ry1 = ry0 - 1.0f;
    t = position[2] + 4096.0f;
    int z0 = int(t) & 255;
    int z1 = (z0 + 1) & 255;
    float rz0 = t - int(t);
    float rz1 = rz0 - 1.0f;

    int i = permutationTable[x0];
    int j = permutationTable[x1];
    int b00 = permutationTable[i + y0];
    int b10 = permutationTable[j + y0];
    int b01 = permutationTable[i + y1];
    int b11 = permutationTable[j + y1];

    // Interpolate each pair along X in place, then combine the two XY slices.
    float u, v;
    // The outer parentheses preserve VC6 scheduling of the gradient loads.
    float sx = (SmoothStep(rx0));
    float sy = (SmoothStep(ry0));
    float sz = (SmoothStep(rz0));

    u = GradientDot(b00 + z0, rx0, ry0, rz0);
    v = GradientDot(b10 + z0, rx1, ry0, rz0);
    u += sx * (v - u);
    float a = u;
    u = GradientDot(b01 + z0, rx0, ry1, rz0);
    v = GradientDot(b11 + z0, rx1, ry1, rz0);
    u += sx * (v - u);
    float b = u;
    float c = InterpolateNoise(sy, a, b);

    u = GradientDot(b00 + z1, rx0, ry0, rz1);
    v = GradientDot(b10 + z1, rx1, ry0, rz1);
    u += sx * (v - u);
    a = u;
    u = GradientDot(b01 + z1, rx0, ry1, rz1);
    v = GradientDot(b11 + z1, rx1, ry1, rz1);
    u += sx * (v - u);
    b = u;
    float d = InterpolateNoise(sy, a, b);
    return InterpolateNoise(sz, c, d);
}

float ZCloth::PerlinNoise(float* position)
{
    return fast_fabs(noise3d(position));
}

// Provisional Windows helper names. The PS2 inlines both in CollidePlanes.
void __fastcall CheckClothPlane(bool& hit, const float* matrix, const float* position,
    const float* size, const float* point, float& distance)
{
    hit = false;
    float delta[3];
    vsub(delta, point, position);
    float x = vdot(delta, matrix + 6);
    float absX = x < 0.0f ? -x : x;
    if (SignedFloatBits(absX) >= SignedFloatBits(size[0]))
        return;
    float z = vdot(delta, matrix);
    float absZ = z < 0.0f ? -z : z;
    if (SignedFloatBits(absZ) >= SignedFloatBits(size[2]))
        return;
    distance = vdot(delta, matrix + 3);
    hit = SignedFloatBits(distance) < 0;
}

void __fastcall ResolveClothPlane(const float* matrix, const float* position,
    float* point, float* previous)
{
    float delta[3];
    vsub(delta, point, position);
    vaddscalar(point, matrix + 3, -vdot(delta, matrix + 3));
    float scale = 0.5f;
    vsub(delta, previous, point);
    vaddscalar(previous, point, delta, scale);
}

void ZCloth::CollidePlanes()
{
    unsigned int i;
    for (i = 0; i < m_obstacleCount; ++i)
    {
        m_obstacleList[i]->GetRootTM(m_planes[i].matrix, m_planes[i].position);
        GetLocalMatPos(m_planes[i].matrix, m_planes[i].position);
        vcpy(m_planes[i].size, m_obstacleList[i]->Size());
    }
    if (m_obstacles)
    {
        for (ZBaseGeom* geom = m_obstacles->m_first; geom; geom = geom->Next)
        {
            ZGEOM* item = geom->m_pExtraGeom;
            if (item != this && item->IsDerivedFrom(ZSTDOBJ::TypeID))
            {
                item->GetRootTM(m_planes[i].matrix, m_planes[i].position);
                GetLocalMatPos(m_planes[i].matrix, m_planes[i].position);
                vcpy(m_planes[i].size, item->m_pBaseGeom->Size());
                ++i;
            }
        }
    }

    // The Windows loop advances both cursors only on free points.
    float* point = m_active->points;
    float* previous = point + m_pointCount * 3;
    for (i = 0; i < m_pointCount; ++i)
    {
        int selected = -1;
        float best = -500.0f;
        if (m_inverseMass[i] == 0.0f)
            continue;
        for (unsigned int j = 0; j < m_planeCount; ++j)
        {
            bool hit;
            float distance;
            CheckClothPlane(hit, m_planes[j].matrix, m_planes[j].position, m_planes[j].size, point, distance);
            if (hit && SignedFloatBits(distance) <= SignedFloatBits(best))
            {
                best = distance;
                selected = j;
            }
        }
        if (selected != -1)
        {
            ResolveClothPlane(m_planes[selected].matrix, m_planes[selected].position, point, previous);
        }
        point += 3;
        previous += 3;
    }
}

char* pClothParameters =
    "int MaxNumberVisible=4;"
    "int Iterations=1;"
    "enum UseWind={NO,STATIC,PERLIN,MOVEMENTBASED};"
    "double WindSpeed[3]={0,0,0};"
    "enum ActorCollision={NONE,HITMAN,ALL};"
    "ZGEOMREFTAB AnchorBoxes;"
    "ZGEOMREFTAB AttachBoxes;"
    "ZGEOMREF AttachGeom;"
    "ZGEOMREFTAB CollisionPlanes;"
    "float Elasticity=1.0;"
    "float Gravity=1500.0;"
    "@int ClothConstaints;";
