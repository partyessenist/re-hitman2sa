#include "missioncontrol.h"

#pragma pack(push, 1)
class CLevelControl32b : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();

    REF m_skin;
    // Earlier Windows registers AlarmTriggered just after the skin.
    // The narrower retail field is unused. Its identity is provisional.
    unsigned short m_alarmTriggered;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(32b);

void CLevelControl32b::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_skin = static_cast<REF>(input);
}

void CLevelControl32b::Init2()
{
    InitScene("C3-2b", true);
    SetSkin(GetPlayer(), m_skin);
}

DEFINE_LEVEL_COMMAND(32b)

DEFINE_ENEMY_CHARACTER_TYPE(32b)

void CLevelControl32b::MissionCompleted()
{
    CompleteScene("C3-2b", "C3-3\\C3-3_Briefing");
}

#pragma pack(push, 1)
class CLaserAlarm : public CBaseEvent<ZBoxPrimitive>
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual int Command(unsigned short, void*);

    unsigned short m_message;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZBoxPrimitive_LaserAlarm32b_ClassInfo(
    "ZBoxPrimitive_LaserAlarm32b", sizeof(CLaserAlarm), 0, "LaserAlarm32b", "ZBoxPrimitive",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CLaserAlarm>::AllocOne);

void CLaserAlarm::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    m_message = static_cast<unsigned short>(input);
}

int CLaserAlarm::Command(unsigned short command, void* data)
{
    if (command == m_message)
        delete m_geom;
    return 0;
}
