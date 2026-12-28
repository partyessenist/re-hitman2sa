#define REH2_SOURCE_FILE "Z:\\code\\engine\\eventsbase\\zparticleemitter.cpp"

#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbread_inline.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zparticle_inline.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zmath_inline.h"
#include "randomtransform_inline.h"
#include "engine/zstdlib/zstring.h"

#pragma pack(push, 1)
class ZParticleEmitter : public CBaseEvent<ZGEOM>
{
public:
    static unsigned short s_msgDeactivate;

    ZParticleEmitter();
    virtual ~ZParticleEmitter();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void ReadInput(DBREAD&);

    REF m_controller;
    unsigned int m_index;
    float m_next;
    TIMETYPE m_start;
    unsigned int m_maxLod;
    REF m_template;
    float m_interval;
    TIMETYPE m_duration;
    V3 m_spread;
    V3 m_angles;
    V3 m_velocity;
    unsigned short m_activate;
    float m_delay;
    MYSTR m_name;
    bool m_autoStart;
    bool m_inactive;
    bool m_stopping;
    bool m_global;
    bool m_hidden;
};
#pragma pack(pop)

static const char* pszParticleEmitterParams =
    "ZGEOMREF rParticleTemplate;"
    "bool bGlobal=true;"
    "bool bHide=false;"
    "float fInterval=1;"
    "float fDeactivate=0;"
    "float fRandomPosition[3]={0,0,0};"
    "float fRandomAngle[3]={0,0,0};"
    "float fSpeed[3]={0,0,0};"
    "MSG msgActivate=Activate;"
    "bool bAutoStart=true;"
    "bool bDeactivate=false;"
    "float StartDelay=0;"
    "char* szParticleTemplateName;"
    "int lShowToLodLevel=7;";

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ParticleEmitter_ClassInfo(
    "ZGEOM_ParticleEmitter", sizeof(ZParticleEmitter), 0, "ParticleEmitter", "ZGEOM",
    0, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZParticleEmitter>::AllocOne);

unsigned short ZParticleEmitter::s_msgDeactivate;

ZParticleEmitter::ZParticleEmitter()
{
}

ZParticleEmitter::~ZParticleEmitter()
{
}

void ZParticleEmitter::ReadInput(DBREAD& input)
{
    m_template = input;
    m_global = (unsigned int)input != 0;
    m_hidden = (unsigned int)input != 0;
    m_interval = input;
    m_duration = TIMETYPE::FromSeconds(input);
    input.GetArray(m_spread);
    input.GetArray(m_angles);
    input.GetArray(m_velocity);
    m_activate = input;
    m_autoStart = (int)input != 0;
    m_inactive = (int)input != 0;
    ReadOptionalFloat(input, m_delay, 0.0f);
    if (input.GetType() == DataTag::String)
        m_name = (char*)input;
    ReadOptionalLong(input, m_maxLod, 7u);
    vscalar(m_angles, 0.01745329252f);
}

bool ZParticleEmitter::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_controller << m_index;
    *game << m_next;
    *game << m_start;
    *game << m_stopping;
    *game << m_maxLod;
    return true;
}

bool ZParticleEmitter::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_controller >> m_index;
    *game >> m_next;
    *game >> m_start;
    *game >> m_stopping;
    *game >> m_maxLod;
    ReadInput(*GetInput());
    return true;
}

void ZParticleEmitter::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
    s_msgDeactivate = REH2_REGISTER_MESSAGE("Deactivate", 155);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_template);
    if (!geom && m_name.Length())
        geom = g_pSysInterface->m_engine->GeomRefToPtr(ZParticleTemplate::FindTemplate(m_name));
    if (geom && geom->IsDerivedFrom(ZParticleTemplate::TypeID))
    {
        static_cast<ZParticleTemplate*>(geom)->GetController(&m_controller, &m_index);
        if (m_hidden)
            m_geom->m_pBaseGeom->Invisible(true);
        m_next = 0.0f;
        m_stopping = false;
        if (!m_hidden)
            m_geom->CameraMessages(true);
        if (m_autoStart)
        {
            m_start = g_pSysInterface->m_frameTime + m_delay;
            if (m_hidden)
                Activate(EventType::FrameUpdate);
        }
    }
    else
        Remove();
}

int ZParticleEmitter::Command(unsigned short command, void*)
{
    if (command == m_activate)
    {
        m_start = g_pSysInterface->m_frameTime + m_delay;
        Activate(EventType::FrameUpdate);
    }
    else if (command == s_msgDeactivate)
    {
        m_stopping = true;
        m_duration = g_pSysInterface->m_frameTime + m_delay;
    }
    else if (command == CameraCommand::Enter)
        Activate(EventType::FrameUpdate);
    else if (command == CameraCommand::Leave)
        Deactivate(EventType::FrameUpdate, false);
    return 0;
}

void ZParticleEmitter::FrameUpdate()
{
    if (m_start.secs > g_pSysInterface->m_frameTime.secs)
        return;
    if (m_duration.secs && (m_start + m_duration).secs < g_pSysInterface->m_frameTime.secs)
    {
        Deactivate(EventType::FrameUpdate, false);
        if (m_inactive)
            m_geom->MakeInactive();
        return;
    }
    if (memcmp(objectName(m_geom), "SmokeBomb", 9) && !m_hidden)
    {
        if (!m_geom->m_pBaseGeom->m_lDrawId)
            return;
        ZDrawEntry* draw = g_pSysInterface->m_currentRender->GetDrawEntry(m_geom->m_pBaseGeom);
        if (!draw || draw->m_lLODLevel > m_maxLod)
            return;
    }
    m_next -= g_pSysInterface->m_frameDelta;
    ZParticleController* controller = ParticleController(m_controller);
    float matrix[9], position[3];
    m_geom->GetRootTM(matrix, position);
    if (m_stopping)
        return;
    while (m_next < 0.0f)
    {
        float randomMatrix[9], randomPosition[3], offset[3], angles[3], velocity[3];
        mcpy(randomMatrix, matrix);
        vcpy(randomPosition, position);
        RandomizePosition(randomPosition, randomMatrix, m_spread, offset);
        RandomizeRotation(randomMatrix, m_angles, angles);
        vcpy(velocity, m_velocity);
        vmmul(velocity, randomMatrix);
        if (!controller->m_pBaseGeom->Active())
            controller->MakeActive();
        TIMETYPE start = g_pSysInterface->m_frameTime + m_next;
        controller->CreateParticle(m_index, randomPosition, velocity, start, start);
        m_next += m_interval;
    }
}

class ZParticleEmitterDebug : public CBaseEvent<ZGEOM>
{
public:
    virtual void FrameUpdate();
    virtual void Init(ZGEOM*, DBREAD&);
};

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ParticleEmitterDebug_ClassInfo(
    "ZGEOM_ParticleEmitterDebug", sizeof(ZParticleEmitterDebug), 0, "ParticleEmitterDebug", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZParticleEmitterDebug>::AllocOne);

void ZParticleEmitterDebug::Init(ZGEOM*, DBREAD&)
{
}

void ZParticleEmitterDebug::FrameUpdate()
{
}
