#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/zstdlib/consolecommand.h"

float fDynDebugKeys;

#pragma pack(push, 1)
class CGuide : public CBaseEvent<ZSTDOBJ>
{
public:
    CGuide();
    virtual ~CGuide();
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual void End();
    virtual void FrameUpdate();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    CConsoleCommandVar* m_debugCommand;
    float m_speed;
    int m_activateKey;
};
#pragma pack(pop)

// SLUS global. Windows type and placement are inferred from storage order.
int Link_Guide;

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_Guide_ClassInfo(
    "ZSTDOBJ_Guide", sizeof(CGuide), 0, "Guide", "ZSTDOBJ",
    0, EventType::Init | EventType::End | EventType::FrameUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CGuide>::AllocOne);

CGuide::CGuide()
{
    m_debugCommand = new CConsoleCommandVar("d_DebugKeys",
        "When set, additional debugging keys are enabled (dynamics and pathfinder)", &fDynDebugKeys);
    g_pSysInterface->RegisterCommand(m_debugCommand);
}

void CGuide::Init(ZSTDOBJ*, DBREAD& input)
{
    m_speed = input;
    m_activateKey = input;
}

void CGuide::End()
{
}

void CGuide::FrameUpdate()
{
    if (fDynDebugKeys != 0.0f && !m_activateKey)
    {
        float position[3];
        m_geom->m_pBaseGeom->GetPos(position);
        m_geom->SetPos(position);
        m_geom->Hide(false);
    }
}

CGuide::~CGuide()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_debugCommand);
    delete m_debugCommand;
}

bool CGuide::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << m_speed;
    *game << m_activateKey;
    return true;
}

bool CGuide::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> m_speed;
    *game >> m_activateKey;
    return true;
}
