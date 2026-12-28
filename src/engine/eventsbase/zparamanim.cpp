#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\zparamanim.cpp"

#include "engine/geomsbase/baseevent.h"
#include "animtiming.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zlight.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zrunparamanim.h"

#pragma pack(push, 1)
class ZParamAnim : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    void RegisterMessages();

    bool m_delete;
    TIMETYPE m_paused;
    TIMETYPE m_start;
    float m_first;
    float m_last;
    ZRunParamAnim m_anim;
    unsigned short m_pause;
    unsigned short m_resume;
    unsigned short m_activate;
    unsigned short m_frameStart;
    unsigned short m_frameEnd;
    bool m_offscreen;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ParamAnim_ClassInfo(
    "ZGEOM_ParamAnim", sizeof(ZParamAnim), 0, "ParamAnim", "ZGEOM",
    100, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZParamAnim>::AllocOne);

void ZParamAnim::Init(ZGEOM*, DBREAD& input)
{
    unsigned int prim = m_geom->m_pBaseGeom->Prim();
    if (!prim && !m_geom->IsDerivedFrom(ZCAMERA::TypeID))
    {
        Remove();
        return;
    }
    if (m_geom->m_pBaseGeom->Prim())
        m_geom->m_pBaseGeom->CreateUniquePrim();
    CHUNKFILE* file = m_geom->GetChunkData(ZRunParamAnim::ChunkName);
    m_start = TIMETYPE();
    m_paused = TIMETYPE();
    m_first = 0.0f;
    m_last = -1.0f;
    RegisterMessages();
    if (!file)
    {
        (char*)m_geom->CalcTotalName(false);
        Remove();
    }
    else
    {
        m_activate = 0;
        m_frameStart = REH2_REGISTER_MESSAGE("FrameStart", 34);
        m_frameEnd = REH2_REGISTER_MESSAGE("FrameEnd", 35);
        m_delete = true;
        m_offscreen = false;
        bool loop = true;
        float fps = 25.0f;
        if (input.IsValid())
        {
            if (!ReadAnimationFlags(input, m_offscreen, loop))
                m_offscreen = false;
            fps = input;
            m_delete = (int)input != 0;
            if (input.GetType() == DataTag::ZMsg)
                m_activate = input;
            if (input.GetType() == DataTag::Float)
            {
                m_first = input;
                m_last = input;
                m_first *= 0.04f;
                m_last *= 0.04f;
            }
        }
        if (!m_anim.Create(file, loop, fps))
            Remove();
    }
    WaitForAnimationCamera(this, m_offscreen);
}

void ZParamAnim::RegisterMessages()
{
    m_pause = REH2_REGISTER_MESSAGE("Pause", 81);
    m_resume = REH2_REGISTER_MESSAGE("UnPause", 82);
}

bool ZParamAnim::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_delete;
    *game << m_activate;
    *game << m_paused;
    *game << m_start;
    *game << m_first;
    *game << m_last;
    m_anim.Save(game);
    return true;
}

bool ZParamAnim::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_delete;
    *game >> m_activate;
    *game >> m_paused;
    *game >> m_start;
    *game >> m_first;
    *game >> m_last;
    CHUNKFILE* file = m_geom->GetChunkData(0x80004);
    RegisterMessages();
    m_anim.Load(game);
    if (!file)
    {
        (char*)m_geom->CalcTotalName(false);
        Remove();
    }
    else
    {
        m_frameStart = REH2_REGISTER_MESSAGE("FrameStart", 118);
        m_frameEnd = REH2_REGISTER_MESSAGE("FrameEnd", 119);
        m_anim.CreateAnims(file);
    }
    return true;
}

void ZParamAnim::FrameUpdate()
{
    if (!m_start.secs)
        m_start = g_pSysInterface->m_frameTime;
    // The sample begins at the requested frame offset, in 1/1024-second ticks.
    TIMETYPE offset;
    offset.secs = (int)(m_first * -REH2_TICKS_PER_SECOND);
    TIMETYPE elapsed = g_pSysInterface->m_frameTime - offset - m_start;
    if (m_anim.Run(elapsed) < 0.0f ||
        (m_last > 0.0f && elapsed.secs > TIMETYPE::FromSeconds(m_last).secs))
    {
        if (m_delete)
            delete m_geom;
        else
            m_geom->MakeInactive();
        return;
    }
    float value;
    if (m_anim.Key(ZRunParamAnim::CameraFOV, value))
        static_cast<ZCAMERA*>(m_geom)->SetFOV(value * (180.0f / 3.14159265f));
    if (m_anim.Key(ZRunParamAnim::LightMultiplier, value))
        static_cast<ZLIGHT*>(m_geom)->SetMultiplier(value);
}

int ZParamAnim::Command(unsigned short command, void* data)
{
    if (!HandleAnimationCamera(this, command, m_offscreen) && command == m_activate)
    {
        Activate(EventType::FrameUpdate);
        m_start = g_pSysInterface->m_frameTime;
        FrameUpdate();
    }
    if (command == m_pause)
        m_paused = g_pSysInterface->m_frameTime;
    else if (command == m_resume)
        m_start.secs += (g_pSysInterface->m_frameTime - m_paused).secs;
    else if (command == m_frameStart)
        m_first = (int)data * 0.04f;
    else if (command == m_frameEnd)
        m_last = (int)data * 0.04f;
    return 0;
}
