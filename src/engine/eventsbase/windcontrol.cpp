#include "engine/geomsbase/cameracommand.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zstdobj.h"
#include "vertexframes.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/timetype_math.inl"
#include <math.h>

class ZWindControl;

#pragma pack(push, 1)
class ZWindElement : public CBaseEvent<ZSTDOBJ>
{
public:
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void SetWindController(ZGEOM*, ZWindControl*);

    ZGEOM* m_source;
    ZWindControl* m_controller;
};

class ZWindControl : public CBaseEvent<ZGEOM>
{
public:
    ZWindControl();
    virtual ~ZWindControl();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();

    void ReadInput(DBREAD&);
    void UpdateWindElement(ZBaseGeom*);

    REFTAB* m_elements;
    float m_elapsed;
    float m_duration;
    float m_previous;
    float m_strength;
    float m_target;
};
#pragma pack(pop)

void ZWindElement::Init(ZSTDOBJ*, DBREAD&)
{
    m_source = 0;
    m_controller = 0;
    m_geom->CameraMessages(true);
}

int ZWindElement::Command(unsigned short message, void*)
{
    if (message == CameraCommand::Enter)
        m_controller->UpdateWindElement(m_geom->m_pBaseGeom);
    return 0;
}

void ZWindElement::SetWindController(ZGEOM* source, ZWindControl* controller)
{
    m_source = source;
    m_controller = controller;
}

bool ZWindElement::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_source);
    return true;
}

bool ZWindElement::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    unsigned int ref;
    *load >> ref;
    m_source = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    m_controller = 0;
    return true;
}

void ZWindElement::Load2()
{
    m_controller = static_cast<ZWindControl*>(m_source->FindEvent("WindControl"));
}

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_WindElement_ClassInfo(
    "ZSTDOBJ_WindElement", sizeof(ZWindElement), 0, "WindElement", "ZSTDOBJ",
    100, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZWindElement>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_WindControl_ClassInfo(
    "ZGEOM_WindControl", sizeof(ZWindControl), 0, "WindControl", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZWindControl>::AllocOne);

ZWindControl::ZWindControl()
{
    m_elements = new REFTAB(32);
    m_elapsed = 0.0f;
    m_duration = 10.0f;
    m_previous = 0.0f;
    m_strength = 0.0f;
    m_target = 1.0f;
}

ZWindControl::~ZWindControl()
{
    delete m_elements;
}

void ZWindControl::ReadInput(DBREAD& input)
{
    input.GetRefTab(m_elements);
    if (m_elements)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_elements, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!geom)
                m_elements->RunDelRef(&it);
            else
            {
                ZWindElement* element = static_cast<ZWindElement*>(geom->AddEventRunTime("ZSTDOBJ_WindElement", 100));
                element->Call(1, geom, 0);
                element->SetWindController(m_geom, this);
            }
        }
    }
}

void ZWindControl::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
}

bool ZWindControl::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << *m_elements;
    *save << m_elapsed << m_duration;
    *save << m_previous << m_target;
    return true;
}

bool ZWindControl::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *load >> *m_elements;
    *load >> m_elapsed >> m_duration;
    *load >> m_previous >> m_target;
    return true;
}

void ZWindControl::UpdateWindElement(ZBaseGeom* geom)
{
    V3 pos;
    vset(pos, 0.0f, 0.0f, 0.0f);
    geom->GetPos(pos);
    float phase = (pos[0] + pos[1] + pos[2]) * 0.01f;
    unsigned int start, step, count;
    ReadVertexFrames(geom, start, step, count);
    if (count & 1)
    {
        unsigned int half = count >> 1;
        unsigned int center = start + half;
        TIMETYPE time = g_pSysInterface->m_frameTime + phase;
        SetVertexFrame(geom, (float)sin(AsSeconds(time)) * m_strength * half + center);
    }
}

void ZWindControl::FrameUpdate()
{
    m_elapsed += g_pSysInterface->m_frameDelta;
    if (m_elapsed > m_duration)
    {
        m_previous = m_target;
        m_target = g_pSysInterface->FRand("Z:\\code\\engine\\eventsbase\\windcontrol.cpp", 172);
        m_elapsed = 0.0f;
    }
    m_strength = m_previous + (m_target - m_previous) * (m_elapsed / m_duration);
    if (m_elements)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_elements, it, ref)
        {
            ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref)->m_pBaseGeom;
            if (geom->Control() & BaseGeomControl::InDrawSet)
                UpdateWindElement(geom);
        }
    }
}
