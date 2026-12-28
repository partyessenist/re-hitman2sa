#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\zmatposanim.cpp"

#include "engine/geomsbase/exgeomflags.h"
#include "engine/eventsbase/zmatposanim.h"
#include "animtiming.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zrunmatposanim_inline.h"
#include "engine/zstdlib/zmath.h"

static const char* pszMatPosAnimParameters =
    "bool RunOffScreen=false;"
    "bool Loop=true;"
    "float FPS=25;"
    "double Offset[3]={0,0,0};"
    "bool Delete=true;"
    "bool DeleteEmptyParent=true;"
    "bool bGetMatPosAtInit=false;"
    "bool bRelative=true;"
    "MSG msgActivate=Activate;"
    "bool bDeactivate=false;"
    "bool bAutoStart=true;"
    "int32 FrameStart=-1;"
    "int32 FrameEnd=-1;"
    "float MaxKeyDistOnCam=50;";

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MatPosAnim_ClassInfo(
    "ZGEOM_MatPosAnim", sizeof(ZMatPosAnim), 0, "MatPosAnim", "ZGEOM",
    100, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZMatPosAnim>::AllocOne);

ZMatPosAnim::ZMatPosAnim()
{
    m_delay = 0.0f;
    m_stopped = TIMETYPE();
    mreset(m_rotation);
}

void ZMatPosAnim::Init(ZGEOM*, DBREAD& input)
{
    CHUNKFILE* keys = m_geom->GetChunkData(ZRunMatPosAnim::ChunkName);
    if (!keys)
    {
        (char*)m_geom->CalcTotalName(true);
        Remove();
        return;
    }
    vset(m_pos, 0.0f, 0.0f, 0.0f);
    m_start = 0;
    m_delete = true;
    m_deleteParent = false;
    m_inactive = false;
    m_offscreen = false;
    m_maxKeyDistOnCam = 50.0f;

    bool loop = true;
    bool initial = false;
    bool relative = true;
    float fps = 25.0f;
    bool active = true;
    int first = 0;
    int last = 0;
    if (input.IsValid())
    {
        ReadAnimationFlags(input, m_offscreen, loop);
        fps = input;
        input.GetArray(m_pos);
        m_delete = (int)input != 0;
        m_deleteParent = (int)input != 0;
        initial = (int)input != 0;
        relative = (int)input != 0;
        m_start = input;
        if (input.GetType() == DataTag::Long)
        {
            m_inactive = (int)input != 0;
            active = (int)input != 0;
            first = input;
            last = input;
            if (input.GetType() == DataTag::Float)
                m_maxKeyDistOnCam = input;
        }
    }
    if (m_geom->m_classInfo->Type() != ZCAMERA::TypeID)
        m_maxKeyDistOnCam = -1.0f;
    m_anim.Create(keys, g_pSysInterface->m_frameTime, loop, fps);
    if (first)
        m_anim.SetFrameStart(first);
    if (last)
        m_anim.SetFrameEnd(last);
    M33 matrix;
    V3 pos;
    mreset(m_matrix);
    if (relative)
    {
        GetAnimLocalMatPos(m_geom, m_matrix, m_pos);
        m_anim.Run(g_pSysInterface->m_frameTime, matrix, pos, -1.0f);
        vmmul(pos, m_rotation);
        CalcAnimOffset(m_matrix, m_pos, matrix, pos);
    }
    if (initial)
    {
        m_anim.Run(g_pSysInterface->m_frameTime, matrix, pos, -1.0f);
        vadd(pos, m_pos);
        m_geom->SetMatPos(matrix, pos);
    }
    if (!active)
    {
        m_offscreen = true;
        Deactivate(EventType::FrameUpdate, false);
    }
    MarkMovingObject(m_geom);
    RegisterMessages();
    WaitForAnimationCamera(this, m_offscreen);
}

bool ZMatPosAnim::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_pos;
    *game << m_matrix;
    *game << m_delete;
    *game << m_inactive;
    *game << m_deleteParent;
    *game << m_start;
    *game << m_rotation;
    *game << m_stopped;
    *game << m_delay;
    *game << m_offscreen;
    *game << m_maxKeyDistOnCam;
    m_anim.Save(game);
    return true;
}

bool ZMatPosAnim::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_pos;
    *game >> m_matrix;
    *game >> m_delete;
    *game >> m_inactive;
    *game >> m_deleteParent;
    *game >> m_start;
    *game >> m_rotation;
    *game >> m_stopped;
    *game >> m_delay;
    *game >> m_offscreen;
    *game >> m_maxKeyDistOnCam;
    CHUNKFILE* keys = m_geom->GetChunkData('KEYS');
    m_anim.SetChunkFile(keys);
    m_anim.Load(game);
    RegisterMessages();
    return true;
}

unsigned short ZMatPosAnim::s_msgFrameStart;
unsigned short ZMatPosAnim::s_msgFrameEnd;
unsigned short ZMatPosAnim::s_msgGetFrameNr;
unsigned short ZMatPosAnim::s_msgStopAnim;
unsigned short ZMatPosAnim::s_msgForceStopAnim;
unsigned short ZMatPosAnim::s_msgRunOffScreen;
unsigned short ZMatPosAnim::s_msgContinueAnim;

void ZMatPosAnim::RegisterMessages()
{
    s_msgFrameStart = REH2_REGISTER_MESSAGE("FrameStart", 168);
    s_msgFrameEnd = REH2_REGISTER_MESSAGE("FrameEnd", 169);
    s_msgGetFrameNr = REH2_REGISTER_MESSAGE("MSG_GetMatPosFrameNr", 170);
    s_msgStopAnim = REH2_REGISTER_MESSAGE("StopAnim", 171);
    s_msgForceStopAnim = REH2_REGISTER_MESSAGE("ForceStopAnim", 172);
    s_msgContinueAnim = REH2_REGISTER_MESSAGE("ContinueAnim", 173);
    s_msgRunOffScreen = REH2_REGISTER_MESSAGE("RunOffScreen", 174);
}

int ZMatPosAnim::Command(unsigned short command, void* data)
{
    if (!HandleAnimationCamera(this, command, m_offscreen))
    {
        if (!(m_stopped.secs >> REH2_TIME_FRACTION_BITS) && command == s_msgStopAnim)
        {
            m_stopped = g_pSysInterface->m_frameTime;
            Deactivate(EventType::FrameUpdate, false);
            return 0;
        }
        else if (command == s_msgForceStopAnim)
        {
            Deactivate(EventType::FrameUpdate, false);
            return 0;
        }
    }
    if ((m_stopped.secs >> REH2_TIME_FRACTION_BITS) && command == s_msgContinueAnim)
    {
        m_stopped = TIMETYPE();
        Activate(EventType::FrameUpdate);
    }
    else if (command == m_start)
    {
        m_anim.SetStartTime(g_pSysInterface->m_frameTime);
        Activate(EventType::FrameUpdate);
        if (m_delay == 0.0f)
            FrameUpdate();
    }
    else if (command == s_msgGetFrameNr)
    {
        if (m_mask & EventType::FrameUpdate)
        {
            M33 matrix;
            V3 pos;
            *(float*)data = m_anim.Run(g_pSysInterface->m_frameTime, matrix, pos, -1.0f);
        }
        else
            *(float*)data = -1.0f;
    }
    else if (command == s_msgFrameStart)
        m_anim.SetFrameStart((int)data);
    else if (command == s_msgFrameEnd)
        m_anim.SetFrameEnd((int)data);
    else if (command == s_msgRunOffScreen)
        RunOffscreen(data != 0);
    return 0;
}

void ZMatPosAnim::FrameUpdate()
{
    M33 matrix;
    V3 pos;
    M33 rotated;
    float frame = m_anim.Run(g_pSysInterface->m_frameTime - m_delay, matrix, pos, m_maxKeyDistOnCam);
    vmmul(pos, m_rotation);
    ApplyAnimRotation(rotated, matrix, m_matrix);
    vadd(pos, m_pos);
    m_geom->SetMatPos(rotated, pos);
    if (frame < 0.0f)
    {
        if (m_delete)
        {
            if (m_deleteParent && static_cast<ZGROUP*>(m_geom->Parent())->m_count == 1)
                delete m_geom->Parent();
            else
                delete m_geom;
        }
        else if (m_inactive)
            m_geom->MakeInactive();
        else
            Deactivate(EventType::FrameUpdate, false);
    }
}

void ZMatPosAnim::SetRotMat(float* matrix)
{
    mcpy(m_rotation, matrix);
}

void ZMatPosAnim::RunOffscreen(bool on)
{
    if (on)
        Activate(EventType::FrameUpdate);
    m_offscreen = on;
}
