#define REH2_INLINE_TIME_CONVERSION
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/reftab_run.h"

#pragma pack(push, 1)
class ZAnimSequence : public CBaseEvent<ZGEOM>
{
public:
    ZAnimSequence();
    virtual ~ZAnimSequence();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();

    void ReadInput(DBREAD&);
    void RefTabSub(REFTAB* output, REFTAB* first, REFTAB* second) const;
    void AddRemapGeom(REF ref, REF copy);
    REF GetRemapGeom(REF ref);
    void SwitchSequenceObjects(REFTAB* from, REFTAB* to);
    void StartToPre();
    void PreToRun();
    void RunToPost();
    void InitSequence();
    void StartSequence();
    void StopSequence();

    unsigned short m_start;
    REFTAB* m_pre;
    REFTAB* m_run;
    REFTAB* m_post;
    unsigned int m_originalAlign;
    unsigned int m_sequenceAlign;
    float m_duration;
    bool m_duplicate;
    TIMETYPE m_started;
    bool m_running;
    // Add returns the payload. Find returns the complete entry.
    struct GeomRemap
    {
        REF original;
        REF copy;
    };
    REFTAB* m_remap;
};
#pragma pack(pop)

static const char* pszAnimSequenceParams =
    "ZGEOMREFTAB ObjectsPre;"
    "ZGEOMREFTAB ObjectsRun;"
    "ZGEOMREFTAB ObjectsPost;"
    "ZGEOMREF OriginalAlign;"
    "ZGEOMREF SequenceAlign;"
    "MSG msgActivate=Activate;"
    "float NrFrames=0;"
    "bool bDuplicate=false;";

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_AnimSequence_ClassInfo(
    "ZGEOM_AnimSequence", sizeof(ZAnimSequence), 0, "AnimSequence", "ZGEOM",
    0, EventType::Init | EventType::End,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZAnimSequence>::AllocOne);

ZAnimSequence::ZAnimSequence() : m_running(false)
{
    m_pre = new REFTAB;
    m_run = new REFTAB;
    m_post = new REFTAB;
    m_remap = new REFTAB(8, sizeof(GeomRemap) / sizeof(REF) - 1);
}

ZAnimSequence::~ZAnimSequence()
{
    delete m_pre;
    delete m_run;
    delete m_post;
    // Both releases leave m_remap alone here.
}

void ZAnimSequence::ReadInput(DBREAD& input)
{
    input.GetRefTab(m_pre);
    input.GetRefTab(m_run);
    input.GetRefTab(m_post);
    m_originalAlign = input;
    m_sequenceAlign = input;
    m_start = input;
    m_duration = input;
    m_duplicate = (int)input != 0;
    m_duration *= 0.04f;
}

void ZAnimSequence::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
    InitSequence();
}

void ZAnimSequence::RefTabSub(REFTAB* output, REFTAB* first, REFTAB* second) const
{
    output->Clear();
    if (first)
    {
        RefRun it;
        REH2_FOR_EACH_REF(first, it, ref)
            if (!second->Exists(ref))
                output->Add(ref);
    }
}

void ZAnimSequence::AddRemapGeom(REF ref, REF copy)
{
    *m_remap->Add(ref) = copy;
}

REF ZAnimSequence::GetRemapGeom(REF ref)
{
    GeomRemap* entry = reinterpret_cast<GeomRemap*>(m_remap->Find(ref));
    return entry ? entry->copy : 0;
}

void ZAnimSequence::SwitchSequenceObjects(REFTAB* from, REFTAB* to)
{
    REFTAB32 objects;
    RefRun it;
    RefTabSub(&objects, from, to);
    objects.RunInitNxtRef(&it);
    unsigned int ref;
    for (ref = objects.RunNxtRef(&it); it._RunPtr; ref = objects.RunNxtRef(&it))
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!geom)
            continue;
        if (m_duplicate)
        {
            unsigned int source = g_pSysInterface->m_engine->GeomPtrToRef(geom);
            geom = g_pSysInterface->m_engine->GeomRefToPtr(GetRemapGeom(source));
            (char*)geom->CalcTotalName(true);
            delete geom;
        }
        else
        {
            (char*)geom->CalcTotalName(true);
            geom->MakeInactive();
        }
    }

    RefTabSub(&objects, to, from);
    objects.RunInitNxtRef(&it);
    for (ref = objects.RunNxtRef(&it); it._RunPtr; ref = objects.RunNxtRef(&it))
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!geom)
            continue;
        if (m_duplicate)
        {
            ZGEOM* copy = geom->Duplicate((ZGROUP*)m_geom->Parent(), 0, 0, 0, true);
            (char*)copy->CalcTotalName(true);
            AddRemapGeom(g_pSysInterface->m_engine->GeomPtrToRef(geom),
                         g_pSysInterface->m_engine->GeomPtrToRef(copy));
            geom = copy;
        }
        else
            (char*)geom->CalcTotalName(true);
        geom->MakeActive();
        geom->InitAll();
    }
}

void ZAnimSequence::StartToPre()
{
    REFTAB32 empty;
    SwitchSequenceObjects(&empty, m_pre);
}

void ZAnimSequence::PreToRun()
{
    SwitchSequenceObjects(m_pre, m_run);
}

void ZAnimSequence::RunToPost()
{
    SwitchSequenceObjects(m_run, m_post);
}

void ZAnimSequence::InitSequence()
{
    StartToPre();
}

void ZAnimSequence::StartSequence()
{
    PreToRun();
    Activate(EventType::FrameUpdate);
    m_started = g_pSysInterface->m_frameTime;
    m_running = true;
}

void ZAnimSequence::StopSequence()
{
    RunToPost();
    Deactivate(EventType::FrameUpdate, false);
    m_running = false;
}

int ZAnimSequence::Command(unsigned short command, void*)
{
    if (command == m_start)
        StartSequence();
    return 1;
}

void ZAnimSequence::FrameUpdate()
{
    if (m_running && g_pSysInterface->m_frameTime.secs > (m_started + m_duration).secs)
        StopSequence();
}
