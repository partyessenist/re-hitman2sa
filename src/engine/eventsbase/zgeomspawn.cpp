#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsextend/allocmany.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath_inline.h"
#include "randomtransform_inline.h"

#pragma pack(push, 1)
class ZGeomSpawn : public CBaseEvent<ZGEOM>
{
public:
    ZGeomSpawn();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual void End();
    virtual bool CheckDeactivate();

    void ReadInput(DBREAD&);

    REF m_source;
    int m_space;
    unsigned short m_start;
    float m_interval;
    float m_duration;
    V3 m_rotation;
    V3 m_offset;
    TIMETYPE m_next;
    TIMETYPE m_started;
    bool m_camera;
    bool m_running;
    bool m_visible;
    bool m_rotate;
    bool m_translate;
    bool m_flagA;
    bool m_flagB;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_GeomSpawn_ClassInfo(
    "ZGEOM_GeomSpawn", sizeof(ZGeomSpawn), 0, "GeomSpawn", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZGeomSpawn>::AllocOne);

ZGeomSpawn::ZGeomSpawn()
{
}

void ZGeomSpawn::ReadInput(DBREAD& input)
{
    m_source = input;
    m_space = input;
    m_start = input;
    m_interval = input;
    m_duration = input;
    (int)input;
    m_camera = (int)input != 0;
    input.GetArray(m_rotation);
    input.GetArray(m_offset);
}

void ZGeomSpawn::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
    m_started = g_pSysInterface->m_frameTime;
    m_next = g_pSysInterface->m_frameTime;
    m_running = false;
    m_visible = false;
    m_rotate = false;
    m_translate = false;
    if (!VectorIsZero(m_rotation))
    {
        m_rotate = true;
        m_rotation[0] *= 0.01745329252f;
        m_rotation[1] *= 0.01745329252f;
        m_rotation[2] *= 0.01745329252f;
    }
    if (!VectorIsZero(m_offset))
        m_translate = true;
    if (!m_camera)
        m_visible = true;
    Deactivate(EventType::FrameUpdate, false);
    if (!m_start)
        m_running = true;
    m_geom->CameraMessages(true);
}

int ZGeomSpawn::Command(unsigned short command, void*)
{
    if (command == CameraCommand::Enter)
    {
        if (m_camera)
        {
            m_visible = true;
            if (m_running && !CheckDeactivate())
                Activate(EventType::FrameUpdate);
        }
    }
    else if (command == CameraCommand::Leave)
    {
        if (m_camera)
        {
            m_visible = false;
            if (m_running)
                Deactivate(EventType::FrameUpdate, false);
        }
    }
    else if (m_start && command == m_start)
    {
        CheckDeactivate();
        if (!m_running)
        {
            m_running = true;
            m_started = g_pSysInterface->m_frameTime;
            m_next = g_pSysInterface->m_frameTime;
            if (m_visible)
                Activate(EventType::FrameUpdate);
        }
    }
    return 0;
}

bool ZGeomSpawn::CheckDeactivate()
{
    if (m_duration != 0.0f && (m_started + m_duration).secs < g_pSysInterface->m_frameTime.secs)
    {
        if (m_start)
        {
            m_running = false;
            Deactivate(EventType::FrameUpdate, false);
        }
        else
            Remove();
        return true;
    }
    return false;
}

bool ZGeomSpawn::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_next;
    *game << m_started;
    *game << m_running;
    *game << m_visible;
    *game << m_rotate;
    *game << m_translate;
    *game << m_flagA;
    *game << m_flagB;
    return true;
}

bool ZGeomSpawn::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    *game >> m_next;
    *game >> m_started;
    *game >> m_running;
    *game >> m_visible;
    *game >> m_rotate;
    *game >> m_translate;
    *game >> m_flagA;
    *game >> m_flagB;
    return true;
}

void ZGeomSpawn::FrameUpdate()
{
    ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(m_source);
    if (!source)
    {
        Remove();
        return;
    }
    TIMETYPE now = g_pSysInterface->m_frameTime;
    while (m_next.secs < now.secs)
    {
        {
            // VC6 expands the conversion but calls the shared tick increment.
            const TIMETYPE step = TIMETYPE::FromSeconds(m_interval);
#pragma inline_depth(0)
            m_next += step;
#pragma inline_depth()
        }
        float matrix[9], position[3];
        m_geom->m_pBaseGeom->GetMatPos(matrix, position);
        if (m_rotate)
        {
            float angles[3];
            RandomizeRotation(matrix, m_rotation, angles);
        }
        if (m_translate)
        {
            float offset[3];
            RandomizePosition(position, matrix, m_offset, offset);
        }
        ZGROUP* parent;
        if (!m_space)
        {
            parent = (ZGROUP*)m_geom->Parent();
            if (parent->IsDerivedFrom(ZAllocMany::TypeID))
            {
                vmmul(position, parent->m_pBaseGeom->Mat());
                vadd(position, parent->m_pBaseGeom->Pos());
                vmmul(matrix + 6, parent->m_pBaseGeom->Mat());
                vmmul(matrix + 3, parent->m_pBaseGeom->Mat());
                vmmul(matrix, parent->m_pBaseGeom->Mat());
                parent = (ZGROUP*)parent->Parent();
            }
        }
        else
        {
            m_geom->Parent()->GetRootMatPos(matrix, position);
            if (m_space == 1)
            {
                parent = m_geom->m_pBaseGeom->GetOwner(true);
                parent->GetLocalMatPos(matrix, position);
            }
            else
                parent = g_pSysInterface->m_engine->m_pRoot;
        }
        ZGEOM* copy = source->DuplicateInit(parent, matrix, position, 0, 0, 0, true);
        if (copy)
            copy->MakeActive();
    }
    CheckDeactivate();
}

void ZGeomSpawn::End()
{
}
