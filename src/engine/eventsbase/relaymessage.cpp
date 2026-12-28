#define REH2_INLINE_TIME_CONVERSION
#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/reftab.h"

#pragma pack(push, 1)
class ZRelayMessage : public CBaseEvent<ZGEOM>
{
public:
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);

    unsigned short m_input;
    unsigned short m_output;
    unsigned int m_target;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RelayMessage_ClassInfo(
    "ZGEOM_RelayMessage", sizeof(ZRelayMessage), 0, "RelayMessage", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZRelayMessage>::AllocOne);

void ZRelayMessage::Init(ZGEOM*, DBREAD& input)
{
    m_input = static_cast<unsigned short>(input);
    m_output = static_cast<unsigned short>(input);
    m_target = static_cast<unsigned int>(input);
}

int ZRelayMessage::Command(unsigned short command, void* data)
{
    if (command == m_input)
        m_geom->SendCommand(m_target, m_output, data);
    return 0;
}

bool ZRelayMessage::Save(ZSaveGame* save)
{
    ZEventBase::Save(save);
    *save << m_input;
    *save << m_output;
    *save << m_target;
    return true;
}

bool ZRelayMessage::Load(ZLoadGame* load)
{
    ZEventBase::Load(load);
    *load >> m_input;
    *load >> m_output;
    *load >> m_target;
    return true;
}

#pragma pack(push, 1)
class ZRelayMessageList : public CBaseEvent<ZGEOM>
{
public:
    ZRelayMessageList();
    virtual ~ZRelayMessageList();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();

    void ReadInput(DBREAD&);
    void RelayMessage(void*);

    unsigned short m_input;
    unsigned short m_output;
    REFTAB* m_targets;
    float m_delay;
    TIMETYPE m_started;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_RelayMessageList_ClassInfo(
    "ZGEOM_RelayMessageList", sizeof(ZRelayMessageList), 0, "RelayMessageList", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZRelayMessageList>::AllocOne);

ZRelayMessageList::ZRelayMessageList()
{
    m_targets = new REFTAB;
}

ZRelayMessageList::~ZRelayMessageList()
{
    delete m_targets;
}

void ZRelayMessageList::ReadInput(DBREAD& input)
{
    m_input = static_cast<unsigned short>(input);
    m_output = static_cast<unsigned short>(input);
    input.GetRefTab(m_targets);
    if (input.GetType() == DataTag::Float)
        m_delay = static_cast<float>(input);
    else
        m_delay = 0.0f;
    if (!m_targets->Count())
        m_targets->Add(g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
}

void ZRelayMessageList::Init(ZGEOM*, DBREAD& input)
{
    ReadInput(input);
}

bool ZRelayMessageList::Save(ZSaveGame* game)
{
    ZEventBase::Save(game);
    *game << m_started;
    *game << m_input;
    *game << m_output;
    *game << *m_targets;
    return true;
}

bool ZRelayMessageList::Load(ZLoadGame* game)
{
    ZEventBase::Load(game);
    *game >> m_started;
    *game >> m_input;
    *game >> m_output;
    m_targets = new REFTAB;
    *game >> *m_targets;
    return true;
}

int ZRelayMessageList::Command(unsigned short command, void* data)
{
    if (command == m_input)
    {
        if (m_delay != 0.0f)
        {
            m_started = g_pSysInterface->m_frameTime;
            Activate(EventType::FrameUpdate);
        }
        else
            RelayMessage(data);
    }
    return 0;
}

void ZRelayMessageList::FrameUpdate()
{
    if (g_pSysInterface->m_frameTime.secs >= (m_started + m_delay).secs)
    {
        RelayMessage(0);
        Deactivate(EventType::FrameUpdate, false);
    }
}

void ZRelayMessageList::RelayMessage(void* data)
{
    if (m_targets)
    {
        RefRun run;
        m_targets->RunInitNxtRef(&run);
        for (unsigned int ref = m_targets->RunNxtRef(&run); run._RunPtr; ref = m_targets->RunNxtRef(&run))
            m_geom->SendCommand(ref, m_output, data);
    }
}
