#define REH2_SOURCE_FILE "Z:\\code\\engine\\dynamics\\rigidbody.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zroom.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbox.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/dynamics/particle.h"
#include "engine/zstdlib/zmath.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/geomsextend/itemvelocity.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/dynamics/triangle_inline.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/geomcenter.h"

class ZIKLNKOBJ;

class CTestRagdoll : public CBaseEvent<ZIKLNKOBJ>
{
public:
    virtual void FrameUpdate();
    virtual void End();
    virtual void Init(ZIKLNKOBJ*, DBREAD&);
};

void CTestRagdoll::Init(ZIKLNKOBJ*, DBREAD&)
{
}

void CTestRagdoll::FrameUpdate()
{
}

void CTestRagdoll::End()
{
}

// SLUS global. Windows type and placement are inferred from storage order.
int LinkRigidBody = 0;

__declspec(dllexport) ZROUTCLASSINFO ZIKLNKOBJ_TestRagdoll_ClassInfo(
    "ZIKLNKOBJ_TestRagdoll", sizeof(CTestRagdoll), 0, "TestRagdoll", "ZIKLNKOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CTestRagdoll>::AllocOne);

#pragma pack(push, 1)
class CRigidBody : public CBaseEvent<ZGEOM>
{
public:
    CRigidBody();
    virtual ~CRigidBody();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();
    virtual void Init(ZGEOM* geom, DBREAD& input);
    virtual void Init2();
    virtual void End();
    virtual int Command(unsigned short message, void* data);
    virtual void FrameUpdate();
    virtual void SetVelocity(SRigidBodyVelocity* velocity);

    void Setup();
    void Setup2();
    void InitVertexReps();
    int AddVertex(V3* vertices, int& count, float* value);
    int GetVertices(V3* vertices);
    void SetMatPosFromTetrahedron();
    void InitCentroid();
    void InitCentroid2();
    void InitParticles();
    void HandleHit(void* data);
    void HandleExplodeMsg(void* data);
    void HandleExplodeBomb(void* data);
    void Enable();
    void Disable();
    float Move(float delta);
    // Provisional return type. Neither call consumes a value.
    void CheckCollision3(ZCollisionBox* box, bool first);
    void ProjectSphereOutFromPlane(float* position, const float* start, float* velocity,
        float* input, float* v1, float* v2, float* v3, float* v4, float* normal, float distance);
    bool IntersectTriangleAndLine3(float* hit, float* start, float* direction,
        float* vertex, float* matrix, float& time, bool twoSided);
    void AdjustFace2(float* p1, float* v1, float mass1, float* p2, float* v2, float mass2,
        float* p3, float* v3, float mass3, float* p4, float* v4, float mass4,
        float* point, float* target, float w1, float w2, float w3, float w4, float squared);
    void SetPos(float* pos);
    void Impact(float* direction, float w1, float w2, float w3, float w4, float squared);
    void Impact(float* point, float* direction);

    struct VertexRep
    {
        float weight[4];
        float squared;
    };

    // The Windows offsets are verified. Member names and scratch layouts are provisional.
    unsigned int m_unknown_0072;
    unsigned short m_msgRigidBodyEnable;
    unsigned short m_msgProjectileHit;
    unsigned short m_msgExplodeBomb;
    unsigned short m_msgIKBomb_Explode;
    unsigned short m_msgActivate;
    unsigned short m_msgSetPosition;
    unsigned short m_msgSetVelocity;
    unsigned short m_msgSetSndInfo;
    unsigned short m_msgFastCollide;
    unsigned short m_msgOldCode;
    unsigned short m_msgSetMaterial;
    ZFastBoxColi1* m_box;
    int m_vertexCount;
    ConstrainedParticleSystem m_system;
    ConstrainedParticleSystem* m_particles;
    float m_matrix[9];
    int m_counter;
    float m_motion;
    float m_threshold;
    float m_position[3];
    bool m_enabled;
    bool m_fastCollide;
    float m_centroid[3];
    float m_localCentroid[3];
    float m_offset[3];
    VertexRep* m_vertexReps;
    int m_sound;
    int m_soundCount;
    int m_soundLimit;
    unsigned int m_material;
    bool m_remove;
    TIMETYPE m_time;
    V3* m_vertices;
    int m_count;
    bool m_oldCode;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_QRigidBody_ClassInfo(
    "ZGEOM_QRigidBody", sizeof(CRigidBody), 0, "QRigidBody", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CRigidBody>::AllocOne);

bool CRigidBody::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    m_particles->SavePositions(save);
    *save << m_matrix;
    *save << m_counter;
    *save << m_threshold;
    *save << m_position;
    *save << m_enabled;
    *save << m_fastCollide;
    *save << m_material;
    *save << m_sound;
    *save << m_soundCount;
    *save << m_soundLimit;
    *save << m_time;
    *save << m_remove;
    return true;
}

bool CRigidBody::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    m_particles->LoadPositions(load);
    *load >> m_matrix;
    *load >> m_counter;
    *load >> m_threshold;
    *load >> m_position;
    *load >> m_enabled;
    *load >> m_fastCollide;
    *load >> m_material;
    *load >> m_sound;
    *load >> m_soundCount;
    *load >> m_soundLimit;
    *load >> m_time;
    *load >> m_remove;
    return true;
}

CRigidBody::CRigidBody() : m_system(ConstrainedParticleSystem::QBody, 5)
{
    m_remove = true;
    m_oldCode = false;
    m_vertices = 0;
    m_msgRigidBodyEnable = REH2_REGISTER_MESSAGE("RigidBodyEnable", 145);
    m_msgProjectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 146);
    m_msgExplodeBomb = REH2_REGISTER_MESSAGE("ExplodeBomb", 147);
    m_msgIKBomb_Explode = REH2_REGISTER_MESSAGE("IKBomb_Explode", 148);
    m_msgActivate = REH2_REGISTER_MESSAGE("Activate", 149);
    m_msgSetPosition = REH2_REGISTER_MESSAGE("SetPosition", 150);
    m_msgSetVelocity = REH2_REGISTER_MESSAGE("SetVelocity", 151);
    m_msgSetSndInfo = REH2_REGISTER_MESSAGE("SetSndInfo", 152);
    m_msgFastCollide = REH2_REGISTER_MESSAGE("FastCollide", 153);
    m_msgOldCode = REH2_REGISTER_MESSAGE("OldCode", 154);
    m_msgSetMaterial = REH2_REGISTER_MESSAGE("SetMaterial", 155);
    m_soundLimit = m_soundCount = 10;
    m_material = 0;
    m_counter = 1000;
    m_motion = 3200.0f;
    m_threshold = 400.0f;
    m_box = 0;
    m_enabled = false;
    m_vertexCount = 0;
    m_vertexReps = 0;
    m_sound = 0;
    m_time = TIMETYPE();
    m_particles = &m_system;
}

void CRigidBody::Setup()
{
    m_fastCollide = false;
    m_geom->m_pBaseGeom->SetControl(0, GeomCollision::Background);
    float size[3];
    m_geom->m_pBaseGeom->GetSize(size);
    m_geom->CreateExData();
    ZEventBase::Deactivate(EventType::FrameUpdate, false);
}

void CRigidBody::Init(ZGEOM*, DBREAD& input)
{
    if (input.IsValid())
    {
        if (input.GetType() == DataTag::Long)
            m_remove = static_cast<int>(input) != 0;
        if (input.GetType() == DataTag::SndRef)
            m_material = static_cast<unsigned int>(input);
        if (input.GetType() == DataTag::Long)
            // With a leading removal flag this reads the packed PRM
            // offset. Setup2 still rebuilds the vertex weights.
            m_soundLimit = static_cast<int>(input);
    }
    m_soundCount = m_soundLimit;
    Setup();
}

void CRigidBody::Setup2()
{
    V3 vertices[1000];
    m_count = GetVertices(vertices);
    m_vertices = vertices;
    InitCentroid();
    InitCentroid2();
    InitParticles();
    InitVertexReps();
    m_geom->m_pBaseGeom->SetControl(0, GeomCollision::Hero);
}

bool __fastcall Solve3x3System(float* matrix, float* value, float* result);

// Four corners of the same regular tetrahedron, in both rest-pose calculations.
static inline void RestTetrahedron(float* a, float* b, float* c, float* d)
{
    vset(a, 50.0f, -20.412415f, -28.867514f);
    vset(b, -50.0f, -20.412415f, -28.867514f);
    vset(c, 0.0f, -20.412415f, 57.735027f);
    vset(d, 0.0f, 61.237247f, 0.0f);
}

void CRigidBody::InitVertexReps()
{
    float a[3], b[3], c[3], d[3];
    RestTetrahedron(a, b, c, d);
    float basis[9], point[3], coords[3];
    vsub(basis, b, a);
    vsub(basis + 3, c, a);
    vsub(basis + 6, d, a);
    m_vertexCount = m_count;
    m_vertexReps = new VertexRep[m_vertexCount];
    for (int i = 0; i < m_count; ++i)
    {
        vcpy(point, m_vertices[i]);
        vsub(point, m_localCentroid);
        vsub(point, a);
        Solve3x3System(basis, point, coords);
        m_vertexReps[i].weight[0] = 1.0f - coords[0] - coords[1] - coords[2];
        m_vertexReps[i].weight[1] = coords[0];
        m_vertexReps[i].weight[2] = coords[1];
        m_vertexReps[i].weight[3] = coords[2];
        m_vertexReps[i].squared =
            m_vertexReps[i].weight[0] * m_vertexReps[i].weight[0] +
            m_vertexReps[i].weight[1] * m_vertexReps[i].weight[1] +
            m_vertexReps[i].weight[2] * m_vertexReps[i].weight[2] +
            m_vertexReps[i].weight[3] * m_vertexReps[i].weight[3];
    }
    float matrix[9], pos[3];
    m_geom->m_pBaseGeom->GetMatPos(matrix, pos);
    SetMatPosFromTetrahedron();
    if (m_geom->Parent())
    {
        m_geom->Parent()->GetLocalPoint(m_position);
        m_geom->Parent()->GetLocalVect(m_matrix + 6);
        m_geom->Parent()->GetLocalVect(m_matrix + 3);
        m_geom->Parent()->GetLocalVect(m_matrix);
    }
    SetMatPosFromTetrahedron();
}

// Windows folds Load2 and Init2. Both call Setup2 on PS2.
void CRigidBody::Load2()
{
    Setup2();
}

void CRigidBody::Init2()
{
    Setup2();
}

int CRigidBody::AddVertex(V3* vertices, int& count, float* value)
{
    float delta[3];
    int i;
    for (i = 0; i < count; ++vertices, ++i)
    {
        vsub(delta, *vertices, value);
        if (vlen2(delta) < 0.001)
            return 0;
    }
    vcpy(*vertices, value);
    ++count;
    return 1;
}

int CRigidBody::GetVertices(V3* vertices)
{
    int count = 0;
    float center[3], size[3];
    STempStrips* strips;
    if (m_geom->IsDerivedFrom(ZSTDOBJ::TypeID))
    {
        unsigned int prim = m_geom->m_pBaseGeom->Prim();
        strips = g_pSysInterface->m_renderer->m_collision->GetStripsFromPrim(prim);
    }
    else
        strips = 0;
    if (strips)
    {
        float* positions = strips->pVertices;
        for (unsigned int i = 0; i < strips->lNrStrips; ++i)
        {
            for (unsigned int j = 0; j < strips->pLengths[i]; ++j)
            {
                float point[3];
                vcpy(point, positions + j * 3);
                AddVertex(vertices, count, point);
            }
            positions += strips->pLengths[i] * 3;
        }
        while (strips)
        {
            STempStrips* next = strips->pNext;
            delete[] strips->pVertices;
            delete[] strips->pLengths;
            delete[] strips->pUniqueId;
            delete strips;
            strips = next;
        }
        return count;
    }
    if (m_geom->m_classInfo->Type() & GeomType::Group)
        static_cast<ZGROUP*>(m_geom)->GetCenSizeRecur(center, size, true);
    else
    {
        REH2_READ_GEOM_BOX(m_geom->m_pBaseGeom, center, size);
    }
    for (int corner = 0; corner < 8; ++corner)
    {
        float point[3];
        switch (corner)
        {
        case 0: vset(point, center[0] + size[0], center[1] + size[1], center[2] + size[2]); break;
        case 1: vset(point, center[0] + size[0], center[1] + size[1], center[2] - size[2]); break;
        case 2: vset(point, center[0] + size[0], center[1] - size[1], center[2] + size[2]); break;
        case 3: vset(point, center[0] + size[0], center[1] - size[1], center[2] - size[2]); break;
        case 4: vset(point, center[0] - size[0], center[1] + size[1], center[2] + size[2]); break;
        case 5: vset(point, center[0] - size[0], center[1] + size[1], center[2] - size[2]); break;
        case 6: vset(point, center[0] - size[0], center[1] - size[1], center[2] + size[2]); break;
        case 7: vset(point, center[0] - size[0], center[1] - size[1], center[2] - size[2]); break;
        }
        AddVertex(vertices, count, point);
    }
    return count;
}

void CRigidBody::End()
{
    if (m_vertexReps)
        delete[] m_vertexReps;
    m_vertexReps = 0;
}

int CRigidBody::Command(unsigned short message, void* data)
{
    if (message == m_msgFastCollide)
        m_fastCollide = true;
    if (message == m_msgOldCode)
        m_oldCode = true;
    if (message == m_msgRigidBodyEnable)
        Enable();
    if (message == m_msgProjectileHit)
        HandleHit(data);
    if (message == m_msgExplodeBomb)
        HandleExplodeBomb(data);
    if (message == m_msgIKBomb_Explode)
        HandleExplodeMsg(data);
    if (message == m_msgActivate)
        Enable();
    if (message == m_msgSetPosition)
        SetPos(static_cast<float*>(data));
    if (message == m_msgSetVelocity)
        SetVelocity(static_cast<SRigidBodyVelocity*>(data));
    if (message == m_msgSetSndInfo)
    {
        int* sound = static_cast<int*>(data);
        m_sound = sound[0];
        m_soundCount = m_soundLimit = sound[1];
    }
    if (message == m_msgSetMaterial)
        m_material = *static_cast<unsigned int*>(data);
    return 0;
}

void CRigidBody::SetMatPosFromTetrahedron()
{
    float a[3], b[3], c[3], d[3], midpoint[3], offset[3];
    m_particles->GetParticlePos(1, a);
    m_particles->GetParticlePos(2, b);
    m_particles->GetParticlePos(3, c);
    m_particles->GetParticlePos(4, d);
    vsub(m_matrix + 6, a, b);
    vnorm(m_matrix + 6);
    vadd(midpoint, a, b);
    vscalar(midpoint, 0.5f);
    vsub(midpoint, c);
    vcross(m_matrix + 3, m_matrix + 6, midpoint);
    vnorm(m_matrix + 3);
    vcross(m_matrix, m_matrix + 6, m_matrix + 3);
    vadd(m_position, a, b);
    vadd(m_position, c);
    vadd(m_position, d);
    vscalar(m_position, 0.25f);
    vmmul(offset, m_localCentroid, m_matrix);
    vsub(m_position, offset);
}

void CRigidBody::FrameUpdate()
{
    if (!m_enabled || !m_vertexCount)
        return;
    float frame = g_pSysInterface->m_frameDelta;
    float remaining = frame;
    float motion = 0.0f;
    if (remaining > 0.05f)
        remaining = 0.05f;
    while (remaining > 0.0f)
    {
        if (remaining > 0.05f)
        {
            motion = Move(0.05f);
            remaining -= 0.05f;
            if (remaining < 0.025f)
                break;
        }
        else
        {
            motion = Move(remaining);
            break;
        }
    }
    m_motion = m_motion * 0.925f + motion;
    if (!m_enabled || m_motion < m_threshold)
    {
        Disable();
        if (m_remove)
            Remove();
    }
    m_threshold *= SignedPower(1.002f, frame * 20.0f);
}

CRigidBody::~CRigidBody()
{
    if ((m_geom->m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized) && m_box)
        delete m_box;
    m_particles = 0;
}

void CRigidBody::InitCentroid()
{
    if (m_geom->IsDerivedFrom(ZSTDOBJ::TypeID))
    {
        vset(m_centroid, 0.0f, 0.0f, 0.0f);
        for (int i = 0; i < m_count; ++i)
            vadd(m_centroid, m_vertices[i]);
        vscalar(m_centroid, 1.0f / m_count);
        vcpy(m_localCentroid, m_centroid);
        m_geom->GetRootPoint(m_centroid);
    }
    else if (!m_geom->IsDerivedFrom(ZSTDOBJ::TypeID))
    {
        if (m_geom->m_classInfo->Type() & GeomType::Group)
        {
            float size[3];
            static_cast<ZGROUP*>(m_geom)->GetCenSizeRecur(m_centroid, size, true);
        }
        else
            m_geom->m_pBaseGeom->GetCen(m_centroid);
        vcpy(m_localCentroid, m_centroid);
        m_geom->GetRootPoint(m_centroid);
    }
}

void CRigidBody::InitCentroid2()
{
    float position[3];
    m_geom->m_pBaseGeom->GetPos(position);
    vcpy(m_offset, m_centroid);
    vsub(m_offset, position);
}

void CRigidBody::InitParticles()
{
    float a[3], b[3], c[3], d[3];
    RestTetrahedron(a, b, c, d);
    float matrix[9];
    mreset(matrix);
    m_geom->GetRootMat(matrix);
    vmmul(a, matrix);
    vmmul(b, matrix);
    vmmul(c, matrix);
    vmmul(d, matrix);
    vadd(a, m_centroid);
    vadd(b, m_centroid);
    vadd(c, m_centroid);
    vadd(d, m_centroid);
    float velocity[3];
    vset(velocity, 0.0f, 0.0f, 0.0f);
    m_particles->InitParticle(1, a, velocity, 1.0f);
    m_particles->InitParticle(2, b, velocity, 1.0f);
    m_particles->InitParticle(3, c, velocity, 1.0f);
    m_particles->InitParticle(4, d, velocity, 1.0f);
    m_particles->InitConstraint(0, 4, 1);
    m_particles->InitConstraint(1, 4, 2);
    m_particles->InitConstraint(2, 4, 3);
    m_particles->InitConstraint(3, 1, 2);
    m_particles->InitConstraint(4, 1, 3);
    m_particles->InitConstraint(5, 2, 3);
    m_particles->SetNumConstraints(6);
}

static float fBombStrength = 5.0f;
static float fBlowDist = 500.0f;
static float fForce = 50.0f;

void CRigidBody::HandleHit(void* data)
{
    SHitInfo* hit = static_cast<SHitInfo*>(data);
    float direction[3], size[3];
    vcpy(direction, hit->collision->ln);
    vnorm(direction);
    m_geom->m_pBaseGeom->GetSize(size);
    if (size[0] < 5.0f)
        size[0] = 5.0f;
    if (size[1] < 5.0f)
        size[1] = 5.0f;
    if (size[2] < 5.0f)
        size[2] = 5.0f;
    float power = fForce;
    vscalar(direction, power);
    Impact(hit->collision->cp, direction);
    Enable();
}

void CRigidBody::HandleExplodeMsg(void* data)
{
    float origin[3], position[3], delta[3];
    vcpy(origin, static_cast<float*>(data));
    m_geom->m_pBaseGeom->GetPos(position);
    vsub(delta, origin, position);
    if (vlen(delta) > fBlowDist)
        return;
    m_particles->BlowBomb(origin, fBombStrength);
    Enable();
}

void CRigidBody::HandleExplodeBomb(void* data)
{
    float origin[3], position[3], delta[3];
    vcpy(origin, static_cast<float*>(data));
    OriginInRoot(position, m_geom);
    vsub(delta, origin, position);
    if (vlen(delta) > fBlowDist)
        return;
    m_particles->BlowBomb(origin, 5.0f);
    Enable();
}

void CRigidBody::Enable()
{
    m_enabled = true;
    m_counter = 1000;
    m_motion = 3200.0f;
    m_threshold = 400.0f;
    m_soundCount = m_soundLimit;
    ZEventBase::Activate(EventType::FrameUpdate);
}

void CRigidBody::Disable()
{
    if (m_box)
        delete m_box;
    m_box = 0;
    m_enabled = false;
    ZEventBase::Deactivate(EventType::FrameUpdate, false);
}

// One interpolation for current and previous particle positions in both
// vertex loops. VC6 changes the particle setter inlining with a member
// helper here. The output and VertexRep arguments must be stable.
#define REH2_VERTEX_POSITION(point, rep, p1, p2, p3, p4) \
    (vscalar((point), (p1), (rep)->weight[0]), \
     vaddscalar((point), (p2), (rep)->weight[1]), \
     vaddscalar((point), (p3), (rep)->weight[2]), \
     vaddscalar((point), (p4), (rep)->weight[3]))

float CRigidBody::Move(float delta)
{
    if (!m_enabled)
        return 0.0f;
    if (m_counter > 0 && !--m_counter)
    {
        m_enabled = false;
        return 0.0f;
    }
    m_geom->GetRootTM(m_matrix, m_position);
    float extra[3] = { 10.0f, 10.0f, 10.0f };
    m_particles->MoveQBody2(delta);

    // VC6 allocates the particle and bound vectors according to these lexical scopes.
    float boxCenter[3], boxSize[3], previous[3];
    float pos2[3], old4[3];
    float mass2, vel1[3];
    {
        float low[3], high[3], point[3], center[3], size[3];
        float pos1[3], pos3[3], pos4[3];
        char buffer[65536];
        float matrix[9], position[3], current[3], last[3];
        float old1[3], old2[3], old3[3];
        float mass3, vel2[3], vel3[3], vel4[3];
        {
            float mass1;
            {
                float mass4;
                float displacement[3];
                vset(low, 1.0e10f, 1.0e10f, 1.0e10f);
                vset(high, -1.0e10f, -1.0e10f, -1.0e10f);
                m_particles->GetParticleValues(1, pos1, vel1, mass1, old1);
                m_particles->GetParticleValues(2, pos2, vel2, mass2, old2);
                m_particles->GetParticleValues(3, pos3, vel3, mass3, old3);
                m_particles->GetParticleValues(4, pos4, vel4, mass4, old4);

                VertexRep* rep = m_vertexReps;
                for (int i = 0; i < m_vertexCount; ++rep, ++i)
                {
                    REH2_VERTEX_POSITION(point, rep, pos1, pos2, pos3, pos4);
                    REH2_VERTEX_POSITION(previous, rep, old1, old2, old3, old4);
                    vmax(high, point);
                    vmin(low, point);
                    vmax(high, previous);
                    vmin(low, previous);
                }
                BoundsMidpoint(center, low, high);
                HalfExtents(size, high, low);
                // Windows executes this add before overwriting all three box dimensions.
                vadd(boxSize, extra);
                vcpy(boxCenter, center);
                vcpy(boxSize, size);

                ZCollisionBox* box = 0;
                if (m_oldCode)
                {
                    float identity[9];
                    if (!m_box)
                    {
                        mreset(identity);
                        m_box = new ZFastBoxColi1(
                            g_pSysInterface->m_engine->m_pRoot, 10.0f, GeomCollision::Hero, false);
                        m_box->EnableGates(true);
                        m_box->SetBox(boxCenter, m_matrix, boxSize, true);
                    }
                    else
                    {
                        mreset(identity);
                        m_box->SetBox(boxCenter, m_matrix, boxSize, false);
                    }
                }
                else
                {
                    box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(buffer, sizeof(buffer));
                    box->SetBox(m_matrix, boxCenter, boxSize);
                    box->GetStrips(GeomCollision::Hero);
                }
                CheckCollision3(box, true);
                m_particles->ProjectConstraints2();
                CheckCollision3(box, false);
                if (!m_oldCode)
                    g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);

                m_geom->GetRootTM(matrix, position);
                SetMatPosFromTetrahedron();
                m_geom->SetRootTM(m_matrix, m_position);
                vsub(displacement, position, m_position);
                if (pos1[1] < -10000.0f)
                    return 0.0f;

                vadd(current, pos1, pos2);
                vadd(current, pos3);
                vadd(current, pos4);
                vadd(last, old1, old2);
                vadd(last, old3);
                vadd(last, old4);
                vscalar(current, 0.25f);
                vscalar(last, 0.25f);
                return vdist(current, last) / (delta * (delta * 50.0f));
            }
        }
    }
}

void CRigidBody::SetPos(float* pos)
{
    vcpy(m_centroid, pos);
    InitParticles();
}

void CRigidBody::SetVelocity(SRigidBodyVelocity* velocity)
{
    float pos[4][3];
    float old[4][3];
    m_particles->GetParticlePos(1, pos[0]);
    m_particles->GetParticlePos(2, pos[1]);
    m_particles->GetParticlePos(3, pos[2]);
    m_particles->GetParticlePos(4, pos[3]);
    vsub(pos[0], m_centroid);
    vsub(pos[1], m_centroid);
    vsub(pos[2], m_centroid);
    vsub(pos[3], m_centroid);
    vmtmul(old[0], pos[0], velocity->matrix);
    vmtmul(old[1], pos[1], velocity->matrix);
    vmtmul(old[2], pos[2], velocity->matrix);
    vmtmul(old[3], pos[3], velocity->matrix);
    vmmul(old[0], velocity->nextMatrix);
    vmmul(old[1], velocity->nextMatrix);
    vmmul(old[2], velocity->nextMatrix);
    vmmul(old[3], velocity->nextMatrix);
    vadd(pos[0], m_centroid);
    vadd(pos[1], m_centroid);
    vadd(pos[2], m_centroid);
    vadd(pos[3], m_centroid);
    float offset[3];
    vsub(offset, velocity->position, velocity->nextPosition);
    vadd(offset, m_centroid);
    vadd(old[0], offset);
    vadd(old[1], offset);
    vadd(old[2], offset);
    vadd(old[3], offset);
    m_particles->SetParticleOldPos(1, old[0]);
    m_particles->SetParticleOldPos(2, old[1]);
    m_particles->SetParticleOldPos(3, old[2]);
    m_particles->SetParticleOldPos(4, old[3]);
    Enable();
}

void CRigidBody::Impact(float* direction, float w1, float w2, float w3, float w4, float squared)
{
    float pos1[3], pos2[3], pos3[3], pos4[3];
    float vel1[3], vel2[3], vel3[3], vel4[3];
    float old1[3], old2[3], old3[3], old4[3];
    float mass1, mass2, mass3, mass4;
    m_particles->GetParticleValues(1, pos1, vel1, mass1, old1);
    m_particles->GetParticleValues(2, pos2, vel2, mass2, old2);
    m_particles->GetParticleValues(3, pos3, vel3, mass3, old3);
    m_particles->GetParticleValues(4, pos4, vel4, mass4, old4);
    vaddscalar(vel1, direction, w1);
    vaddscalar(vel2, direction, w2);
    vaddscalar(vel3, direction, w3);
    vaddscalar(vel4, direction, w4);
    vaddscalar(old1, direction, -w1);
    vaddscalar(old2, direction, -w2);
    vaddscalar(old3, direction, -w3);
    vaddscalar(old4, direction, -w4);
    m_particles->SetParticleValues(1, pos1, vel1, mass1, old1);
    m_particles->SetParticleValues(2, pos2, vel2, mass2, old2);
    m_particles->SetParticleValues(3, pos3, vel3, mass3, old3);
    m_particles->SetParticleValues(4, pos4, vel4, mass4, old4);
}

void CRigidBody::Impact(float* point, float* direction)
{
    // Scope the mass outputs separately to retain the observed VC6 stack order.
    float mass2, mass3;
    {
        float mass1;
        {
            float mass4;
            float relative[3];
            vcpy(relative, point);
            float pos1[3], pos2[3], pos3[3], pos4[3];
            float vel1[3], vel2[3], vel3[3], vel4[3];
            m_particles->GetParticleValues(1, pos1, vel1, mass1);
            m_particles->GetParticleValues(2, pos2, vel2, mass2);
            m_particles->GetParticleValues(3, pos3, vel3, mass3);
            m_particles->GetParticleValues(4, pos4, vel4, mass4);
            float basis[9], coords[3];
            vsub(basis, pos2, pos1);
            vsub(basis + 3, pos3, pos1);
            vsub(basis + 6, pos4, pos1);
            vsub(relative, pos1);
            Solve3x3System(basis, relative, coords);
            float w2 = coords[0];
            float w3 = coords[1];
            float w4 = coords[2];
            float first = 1.0f - w2 - w3 - w4;
            float squared = first * first + w2 * w2 + w3 * w3 + w4 * w4;
            Impact(direction, first, w2, w3, w4, squared);
        }
    }
}

#include "engine/texbase.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/audio/impactsound_inline.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/timetype_math.inl"

void CRigidBody::CheckCollision3(ZCollisionBox* box, bool first)
{
    float soundPos[3];
    float soundNormal[3];
    ZBaseGeom* ground;
    bool hit;
    float pos1[3], vel1[3], old1[3], mass1;
    float pos2[3], vel2[3], old2[3], mass2;
    float pos3[3], vel3[3], old3[3], mass3;

    m_particles->GetParticleValues(1, pos1, vel1, mass1, old1);
    m_particles->GetParticleValues(2, pos2, vel2, mass2, old2);
    m_particles->GetParticleValues(3, pos3, vel3, mass3, old3);
    // The fourth particle and the collision temporaries have a shorter
    // scope. VC6 also distinguishes centerHit from each vertexHit.
    {
        float pos4[3], vel4[3], old4[3], mass4;

        float center[3];
        float originalCenter[3];
        float centerVelocity[3];
        float previousCenter[3];
        float normal[3];
        float newCenter[3];
        float newVelocity[3];
        float point[3];
        float target[3];
        float previous[3];

        m_particles->GetParticleValues(4, pos4, vel4, mass4, old4);

        vadd(center, pos1, pos2);
        vadd(center, pos3);
        vadd(center, pos4);
        vscalar(center, 0.25f);
        vcpy(originalCenter, center);
        vadd(centerVelocity, vel1, vel2);
        vadd(centerVelocity, vel3);
        vadd(centerVelocity, vel4);
        vscalar(centerVelocity, 0.25f);
        vadd(previousCenter, old1, old2);
        vadd(previousCenter, old3);
        vadd(previousCenter, old4);
        vscalar(previousCenter, 0.25f);

        bool centerHit = false;
        hit = false;
        if (m_oldCode)
        {
            REFTAB* list = m_box->m_pFaceList;
            if (list)
            {
                RefRun run;
                list->RunInitNxtRef(&run);
                SFastBoxColiTri* tri;
                while ((tri = reinterpret_cast<SFastBoxColiTri*>(m_box->m_pFaceList->RunNxtRefPtr(&run))) != 0)
                {
                    if (g_pSysInterface->m_engine->GeomRefToPtr(tri->m_rGeom) == m_geom)
                        continue;
                    float point[3], direction[3];
                    vsub(direction, center, previousCenter);
                    float time;
                    // Keep the address distinct from the inlined normal calculation.
                    float* const& fraction = &time;
                    if (IntersectTriangleAndLine3(point, previousCenter, direction, tri->m_avVerts[0], tri->m_mTri, *fraction, false)
                        && *fraction >= 0.0f && *fraction <= 1.0f)
                    {
                        vcpy(normal, tri->m_vTriNorm);
                        ProjectSphereOutFromPlane(newCenter, point, newVelocity, centerVelocity,
                            vel1, vel2, vel3, vel4, tri->m_vTriNorm, 1.0f);
                        vcpy(center, newCenter);
                        vcpy(centerVelocity, newVelocity);
                        centerHit = true;
                        ground = g_pSysInterface->m_engine->GeomRefToBasePtr(tri->m_rGeom);
                    }
                }
            }
        }
        else
        {
            SExtendedImpactInfo impact;
            impact.fPercent = 1.0f;
            float direction[3], localStart[3], localEnd[3];
            {
                vsub(direction, center, previousCenter);
                box->GetLocalPoint(localStart, previousCenter);
                box->GetLocalPoint(localEnd, center);
                float localDir[3];
                vsub(localDir, localEnd, localStart);
                if (box->CalcLineCollisionLocal(&impact, localStart, localDir, false))
                {
                    float time = impact.fPercent;
                    float point[3];
                    vaddscalar(point, previousCenter, direction, time);
                    if (time >= -0.01f && time <= 1.01f)
                    {
                        CalcNormal(normal, impact.vP1, impact.vP2, impact.vP3);
                        box->GetRootVect(normal);
                        ProjectSphereOutFromPlane(newCenter, point, newVelocity, centerVelocity,
                            vel1, vel2, vel3, vel4, normal, 1.0f);
                        vcpy(center, newCenter);
                        vcpy(centerVelocity, newVelocity);
                        centerHit = true;
                        ground = impact.pBaseGeom;
                    }
                }
            }
        }

        if (centerHit)
        {
            float correction[3];
            vsub(correction, newCenter, originalCenter);
            vadd(pos1, correction);
            vadd(pos2, correction);
            vadd(pos3, correction);
            vadd(pos4, correction);
            vcpy(center, newCenter);
            m_particles->SetParticleValues(1, pos1, vel1);
            m_particles->SetParticleValues(2, pos2, vel2);
            m_particles->SetParticleValues(3, pos3, vel3);
            m_particles->SetParticleValues(4, pos4, vel4);
            hit = true;
            vcpy(soundPos, center);
            vcpy(soundNormal, normal);
        }

        if (!first)
            return;
        VertexRep* rep = m_vertexReps;
        for (int i = 0; i < m_vertexCount; ++rep, ++i)
        {
            REH2_VERTEX_POSITION(point, rep, pos1, pos2, pos3, pos4);
            // Capturing the completed point by reference retains VC6 stack reuse.
            const float* const& weightedPoint = point;
            vcpy(target, weightedPoint);
            REH2_VERTEX_POSITION(previous, rep, old1, old2, old3, old4);
            bool vertexHit = false;

            if (m_oldCode)
            {
                REFTAB* list = m_box->m_pFaceList;
                if (list)
                {
                    RefRun run;
                    list->RunInitNxtRef(&run);
                    SFastBoxColiTri* tri;
                    while ((tri = reinterpret_cast<SFastBoxColiTri*>(m_box->m_pFaceList->RunNxtRefPtr(&run))) != 0)
                    {
                        if (g_pSysInterface->m_engine->GeomRefToPtr(tri->m_rGeom) == m_geom)
                            continue;

                        float direction[3], intersection[3];
                        vsub(direction, target, center);
                        float time;
                        float* const& fraction = &time;
                        if (IntersectTriangleAndLine3(intersection, center, direction, tri->m_avVerts[0], tri->m_mTri, *fraction, false)
                            && *fraction >= 0.0f && *fraction <= 1.0f)
                        {
                            float delta[3], projected[3];
                            vsub(delta, tri->m_avVerts[0], target);
                            vaddscalar(target, tri->m_vTriNorm, vdot(delta, tri->m_vTriNorm));
                            vsub(delta, tri->m_avVerts[0], previous);
                            vaddscalar(projected, previous, tri->m_vTriNorm, vdot(delta, tri->m_vTriNorm));
                            vsub(delta, target, projected);
                            vaddscalar(target, projected, delta, 0.1f);
                            vertexHit = true;
                            ground = g_pSysInterface->m_engine->GeomRefToBasePtr(tri->m_rGeom);
                        }
                    }
                }
            }
            else
            {
                SExtendedImpactInfo impact;
                impact.fPercent = 1.0f;
                float direction[3], localStart[3], localEnd[3], localDir[3];
                vsub(direction, point, center);
                box->GetLocalPoint(localStart, center);
                box->GetLocalPoint(localEnd, point);
                vsub(localDir, localEnd, localStart);
                if (box->CalcLineCollisionLocal(&impact, localStart, localDir, false))
                {
                    float time = impact.fPercent;
                    float vertex[3];
                    box->GetRootPoint(vertex, impact.vP1);
                    if (time >= 0.0f && time <= 1.0f)
                    {
                        CalcNormal(normal, impact.vP1, impact.vP2, impact.vP3);
                        box->GetRootVect(normal);
                        float delta[3], projected[3];
                        vsub(delta, vertex, target);
                        vaddscalar(target, normal, vdot(delta, normal));
                        vsub(delta, vertex, previous);
                        vaddscalar(projected, previous, normal, vdot(delta, normal));
                        vsub(delta, target, projected);
                        vaddscalar(target, projected, delta, 0.1f);
                        vertexHit = true;
                        ground = impact.pBaseGeom;
                    }
                }
            }
            if (vertexHit)
            {
                AdjustFace2(pos1, vel1, mass1, pos2, vel2, mass2, pos3, vel3, mass3, pos4, vel4, mass4,
                    point, target, rep->weight[0], rep->weight[1], rep->weight[2], rep->weight[3], rep->squared);
                m_particles->SetParticleValues(1, pos1, vel1);
                m_particles->SetParticleValues(2, pos2, vel2);
                m_particles->SetParticleValues(3, pos3, vel3);
                m_particles->SetParticleValues(4, pos4, vel4);
                if (!hit)
                {
                    hit = true;
                    vcpy(soundPos, center);
                    // The old vertex path leaves normal untouched, even if
                    // the earlier centroid pass never set it.
                    vcpy(soundNormal, normal);
                }
            }
        }
    }

    if (hit && g_pSysInterface->m_sound)
    {
        if (m_soundCount && g_pSysInterface->m_frameTime - m_time > TIMETYPE::FromSeconds(0.15f))
        {
            int material = 0, surface = 0;
            if (ground)
            {
                unsigned int prim = ground->Prim();
                ZTextureBase* texture =
                    g_pSysInterface->m_renderer->m_frame->GetTextureFromPrim(prim);
                if (texture)
                {
                    ZMaterialDesc* descriptor = g_pSysInterface->m_engine->GetMaterialDesc(texture->GetTextureTypeId());
                    surface = ImpactMaterial(descriptor);
                }
                if (m_material)
                    material = m_material;
                int wave = g_pSysInterface->m_sound->GetMapping(material, surface);
                if (!wave)
                {
                    surface = g_pSysInterface->m_sound->FindMaterial("default");
                    wave = g_pSysInterface->m_sound->GetMapping(material, surface);
                }
                if (wave)
                {
                    float matrix[9];
                    mreset(matrix);
                    createmat(matrix, soundNormal, 0);
                    SREF ref = ground->GetOwnerRoom()->AddSound3d(matrix, soundPos, wave, 0, 0, 0);
                    if (ref)
                    {
                        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                        if (sound)
                            REH2_SET_IMPACT_PITCH(sound, 150.0f, 1401);
                    }
                }
            }
            --m_soundCount;
        }
        m_time = g_pSysInterface->m_frameTime;
    }
}

static __forceinline void ProjectParticleVelocity(float* velocity, const float* direction, const float* normal)
{
    vaddscalar(velocity, normal, -vdot(direction, normal));
    if (vlen2(velocity) < 9.0f)
        vset(velocity, 0.0f, 0.0f, 0.0f);
    else
        vscalar(velocity, 0.9f);
}

#undef REH2_VERTEX_POSITION

void CRigidBody::ProjectSphereOutFromPlane(float* position, const float* start, float* velocity,
    float* input, float* v1, float* v2, float* v3, float* v4, float* normal, float distance)
{
    vcpy(velocity, input);
    float dot = vdot(input, normal);
    if (dot < 0.0f)
    {
        ProjectParticleVelocity(v1, v1, normal);
        ProjectParticleVelocity(v2, v2, normal);
        // The last two projections also use the first particle for the dot product.
        ProjectParticleVelocity(v3, v1, normal);
        ProjectParticleVelocity(v4, v1, normal);
        vadd(velocity, v1, v2);
        vadd(velocity, v3);
        vadd(velocity, v4);
        vscalar(velocity, 0.25f);
    }
    vaddscalar(position, start, normal, distance);
}

// Uses the particle endpoint tests and the reciprocal form of the fast box test.
bool CRigidBody::IntersectTriangleAndLine3(float* hit, float* start, float* direction,
    float* vertex, float* matrix, float& time, bool twoSided)
{
    return IntersectDynamicsTriangle<MultiplyReciprocal>(hit, start, direction, vertex, matrix, time, twoSided);
}

void CRigidBody::AdjustFace2(float* p1, float* v1, float mass1, float* p2, float* v2, float mass2,
    float* p3, float* v3, float mass3, float* p4, float* v4, float mass4,
    float* point, float* target, float w1, float w2, float w3, float w4, float squared)
{
    float displacement[3], direction[3], velocity[3];
    vsub(displacement, target, point);
    vnorm(direction, displacement);
    float factor = 1.0f / squared;
    vaddscalar(p1, displacement, w1 * factor);
    vaddscalar(p2, displacement, w2 * factor);
    vaddscalar(p3, displacement, w3 * factor);
    vaddscalar(p4, displacement, w4 * factor);
    vscalar(velocity, v1, w1);
    vaddscalar(velocity, v2, w2);
    vaddscalar(velocity, v3, w3);
    vaddscalar(velocity, v4, w4);
}
