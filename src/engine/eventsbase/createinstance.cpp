#define REH2_INLINE_TIME_CONVERSION
#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"

// Windows registration. The earlier export names CCreateInstance. Two command slots are provisional.
#pragma pack(push, 1)
class CCreateInstance : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual void CreateInstances();
    virtual void DeleteInstances();

    REFTAB* m_sources;
    REFTAB* m_instances;
    unsigned int m_transform;
    unsigned short m_create;
    unsigned short m_delete;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_CreateInstance_ClassInfo(
    "ZGEOM_CreateInstance", sizeof(CCreateInstance), 0, "CreateInstance", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCreateInstance>::AllocOne);

void CCreateInstance::Init(ZGEOM*, DBREAD& input)
{
    m_sources = new REFTAB(2, 0);
    m_instances = new REFTAB(2, 0);
    input.GetRefTab(m_sources);
    m_transform = static_cast<unsigned int>(input);
    m_create = static_cast<unsigned short>(input);
    m_delete = static_cast<unsigned short>(input);
}

void CCreateInstance::End()
{
    if (m_sources)
    {
        delete m_sources;
        m_sources = 0;
    }
    if (m_instances)
    {
        delete m_instances;
        m_instances = 0;
    }
}

int CCreateInstance::Command(unsigned short command, void*)
{
    if (command == m_create)
        CreateInstances();
    else if (command == m_delete)
        DeleteInstances();
    return 0;
}

void CCreateInstance::CreateInstances()
{
    DeleteInstances();
    ZGEOM* transform = g_pSysInterface->m_engine->GeomRefToPtr(m_transform);
    if (!transform)
        transform = m_geom;
    float matrix[9], position[3];
    transform->GetRootTM(matrix, position);
    if (m_sources)
    {
        RefRun iter;
        m_sources->RunInitNxtRef(&iter);
        for (unsigned int ref = m_sources->RunNxtRef(&iter); iter._RunPtr; ref = m_sources->RunNxtRef(&iter))
        {
            ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (source)
            {
                ZBaseGeom* base = transform->m_pBaseGeom;
                ZGEOM* copy = source->DuplicateInit(base->GetOwner(true),
                    matrix, position, 0, 0, 0, true);
                if (copy)
                    m_instances->Add(g_pSysInterface->m_engine->GeomPtrToRef(copy));
            }
        }
    }
}

void CCreateInstance::DeleteInstances()
{
    if (m_instances)
    {
        RefRun iter;
        m_instances->RunInitNxtRef(&iter);
        for (unsigned int ref = m_instances->RunNxtRef(&iter); iter._RunPtr; ref = m_instances->RunNxtRef(&iter))
        {
            ZGEOM* copy = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (copy)
                delete copy;
        }
    }
    m_instances->Clear();
}
