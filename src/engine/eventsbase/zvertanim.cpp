#define REH2_INLINE_TIME_CONVERSION
#include "engine/geomsbase/exgeomflags.h"
#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/baseevent.h"
#include "animtiming.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/zgroup.h"
#include "vertexframes.h"

#pragma pack(push, 1)
class ZVertAnim : public CBaseEvent<ZSTDOBJ>
{
public:
    ZVertAnim();
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();

    unsigned short m_activate;
    float m_frame;
    unsigned int m_frameStart;
    unsigned int m_frameEnd;
    TIMETYPE m_start;
    float m_fps;
    bool m_runOffScreen;
    bool m_forceUpdate;
    bool m_delete;
    bool m_deleteEmptyParent;
    bool m_deactivate;
    bool m_loop;
};
#pragma pack(pop)

static const char* pszVertAnimParameters =
    "bool RunOffScreen=false;"
    "bool Loop=true;"
    "float FPS=25;"
    "bool Delete=true;"
    "bool DeleteEmptyParent=true;"
    "MSG msgActivate=Activate;"
    "bool bForceUpdate=false;"
    "bool bDeactivate=false;"
    "bool bAutoStart=true;"
    "int32 FrameStart;"
    "int32 FrameEnd;";

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_VertAnim_ClassInfo(
    "ZSTDOBJ_VertAnim", sizeof(ZVertAnim), 0, "VertAnim", "ZSTDOBJ",
    100, EventType::Init | EventType::End | EventType::FrameUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZVertAnim>::AllocOne);

ZVertAnim::ZVertAnim()
{
    m_frame = 0.0f;
}

void ZVertAnim::Init(ZSTDOBJ*, DBREAD& input)
{
    m_loop = true;
    m_delete = true;
    m_deleteEmptyParent = false;
    m_forceUpdate = false;
    m_activate = 0;
    m_fps = 25.0f;
    m_runOffScreen = false;
    bool autoStart = true;
    if (input.IsValid())
    {
        if (!ReadAnimationFlags(input, m_runOffScreen, m_loop))
            m_runOffScreen = false;
        m_fps = input;
        m_delete = (int)input != 0;
        m_deleteEmptyParent = (int)input != 0;
        m_activate = input;
        m_forceUpdate = (int)input != 0;
        if (input.GetType() == DataTag::Long)
        {
            m_deactivate = (int)input != 0;
            autoStart = (int)input != 0;
            m_frameStart = input;
            m_frameEnd = input;
        }
    }
    MarkMovingObject(m_geom);
    if (!autoStart)
        Deactivate(EventType::FrameUpdate, false);
    m_start = g_pSysInterface->m_frameTime;
    unsigned int first, step, count;
    if (!ReadVertexFrames(m_geom->m_pBaseGeom, first, step, count))
    {
        Remove();
        return;
    }
    m_frame = (float)first;
    m_geom->CameraMessages(true);
    if (!m_runOffScreen)
        Deactivate(EventType::FrameUpdate, false);
}

bool ZVertAnim::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_activate;
    *game << m_forceUpdate;
    *game << m_delete;
    *game << m_deleteEmptyParent;
    *game << m_deactivate;
    *game << m_start;
    *game << m_fps;
    *game << m_loop;
    *game << m_frame;
    return true;
}

bool ZVertAnim::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_activate;
    *game >> m_forceUpdate;
    *game >> m_delete;
    *game >> m_deleteEmptyParent;
    *game >> m_deactivate;
    *game >> m_start;
    *game >> m_fps;
    *game >> m_loop;
    *game >> m_frame;
    return true;
}

int ZVertAnim::Command(unsigned short command, void*)
{
    if (command == CameraCommand::Enter)
    {
        if (!m_runOffScreen)
            Activate(EventType::FrameUpdate);
        SetVertexFrame(m_geom->m_pBaseGeom, m_frame);
    }
    else if (command == CameraCommand::Leave)
    {
        if (!m_runOffScreen)
            Deactivate(EventType::FrameUpdate, false);
    }
    else if (command == m_activate)
    {
        Activate(EventType::FrameUpdate);
        m_start = g_pSysInterface->m_frameTime;
        m_frame = 0.0f;
        FrameUpdate();
    }
    return 0;
}

void ZVertAnim::FrameUpdate()
{
    unsigned int first, step, count;
    if (!ReadVertexFrames(m_geom->m_pBaseGeom, first, step, count))
    {
        Remove();
        return;
    }
    __int64 last = first + (count - 1) * step;
    __int64 elapsed = g_pSysInterface->m_frameTime.secs - m_start.secs;
    __int64 frame = elapsed * (__int64)m_fps + (__int64)first * REH2_TICKS_PER_SECOND;
    if (!m_loop && frame > (last << REH2_TIME_FRACTION_BITS))
    {
        m_geom->m_pBaseGeom->CalcMaxMin();
        if (m_delete)
        {
            if (m_deleteEmptyParent && ((ZGROUP*)m_geom->Parent())->m_count == 1)
                delete m_geom->Parent();
            else if (m_delete)
                delete m_geom;
        }
        else if (m_deactivate)
            m_geom->MakeInactive();
        else
            Deactivate(EventType::FrameUpdate, false);
        return;
    }
    float phase = (float)(((frame - first) / step) % ((count - 1) << REH2_TIME_FRACTION_BITS)) / REH2_TICKS_PER_SECOND;
    m_frame = phase * step + first;
    SetVertexFrame(m_geom->m_pBaseGeom, m_frame);
}
