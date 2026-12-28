#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/reftab.h"

// Earlier Windows registration. Source and virtual helper names remain provisional.
#pragma pack(push, 1)
class CWaves : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void FrameUpdate();
    virtual void End();
    virtual void UpdateWaves();
    virtual void Unknown88(void*);
    virtual void VisitList(ZLIST*);
    virtual void Unknown90(void*);
    virtual void VisitGeometry(ZGEOM*);

    struct Entry
    {
        unsigned int m_values[7];
        void* m_first;
        void* m_second;
    };
    REFTAB* m_entries;
    float m_waveNumber;
    float m_waveRadius;
    float m_angularFrequency;
    // The earlier descriptor spells this first vector WaveAint32.
    float m_waveA[3];
    float m_waveDirection[3];
    int m_relative;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_Waves_ClassInfo(
    "ZGEOM_Waves", sizeof(CWaves), 0, "Waves", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CWaves>::AllocOne);

void CWaves::UpdateWaves()
{
}

void CWaves::Unknown88(void*)
{
}

void CWaves::Unknown90(void*)
{
}

void CWaves::VisitGeometry(ZGEOM*)
{
}

void CWaves::Init(ZGEOM*, DBREAD& input)
{
    float waveLen = input;
    m_waveRadius = input;
    float cycleTime = input;
    m_waveA[0] = input;
    m_waveA[1] = input;
    m_waveA[2] = input;
    m_waveDirection[0] = input;
    m_waveDirection[1] = input;
    m_waveDirection[2] = input;
    m_relative = input;
    m_angularFrequency = 6.2831853f / cycleTime;
    m_waveNumber = 6.2831853f / (waveLen * 100.0f);
    m_entries = new REFTAB(8, sizeof(Entry) / sizeof(REF) - 1);
    VisitGeometry(m_geom);
}

void CWaves::FrameUpdate()
{
    UpdateWaves();
}

void CWaves::End()
{
    if (m_entries)
    {
        RefRun run;
        m_entries->RunInitNxtRef(&run);
        Entry* entry;
        while ((entry = reinterpret_cast<Entry*>(m_entries->RunNxtRefPtr(&run))) != 0)
        {
            if (!m_relative)
                ::operator delete(entry->m_first);
            ::operator delete(entry->m_second);
        }
    }
    delete m_entries;
}

void CWaves::VisitList(ZLIST* list)
{
    if (list->m_refs)
    {
        RefRun run;
        list->m_refs->RunInitNxtRef(&run);
        unsigned int ref = list->m_refs->RunNxtRef(&run);
        while (run._RunPtr)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            VisitGeometry(geom);
            ref = list->m_refs->RunNxtRef(&run);
        }
    }
}
