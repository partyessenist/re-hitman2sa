#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zlist.h"
#include "engine/drawing/renderbase.h"

// Earlier Windows registration. Source and field names remain provisional.
#pragma pack(push, 1)
class CIKBomb : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST*, DBREAD&);
    virtual void End();
    virtual int Command(unsigned short, void*);
    virtual void TimeUpdate();
    void Clear();

    unsigned int m_bomb;
    unsigned short m_bombExplode;
    REFTAB* m_refs;
    int m_explosion;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZLIST_IKBomb_ClassInfo(
    "ZLIST_IKBomb", sizeof(CIKBomb), 0, "IKBomb", "ZLIST",
    0, EventType::Init | EventType::End | EventType::TimeUpdate | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CIKBomb>::AllocOne);

void CIKBomb::Init(ZLIST*, DBREAD& input)
{
    m_bomb = input;
    m_bombExplode = input;
    m_explosion = input;
    m_refs = new REFTAB;
}

void CIKBomb::End()
{
    Clear();
    delete m_refs;
}

int CIKBomb::Command(unsigned short, void*)
{
    return 0;
}

void CIKBomb::TimeUpdate()
{
    if (g_pSysInterface->m_currentRender)
        g_pSysInterface->m_engine->GeomRefToPtr(g_pSysInterface->m_currentRender->GetCamera(0));
}

void CIKBomb::Clear()
{
    if (m_refs)
    {
        RefRun it;
        m_refs->RunInitNxtRef(&it);
        for (unsigned int ref = m_refs->RunNxtRef(&it); it._RunPtr; ref = m_refs->RunNxtRef(&it))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom)
                delete geom;
            m_refs->RunDelRef(&it);
        }
    }
}
