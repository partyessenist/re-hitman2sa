#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c6_2.cpp"

#include "missioncontrol.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zgeom_inline.h"

#pragma pack(push, 1)
class CLevelControl62 : public CLevelControl
{
public:
    CLevelControl62();
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual ECharacterType GetCharacterType(REF) const;
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void MissionCompleted();

    REF m_doctor;
    unsigned short m_drinkPoisoned;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(62);

CLevelControl62::CLevelControl62()
{
    m_drinkPoisoned = REH2_REGISTER_MESSAGE("DrinkPoisoned", 8);
}

void CLevelControl62::Init2()
{
    InitScene("C6-2", true);
    m_doctor = FindActor("DoctorKraut");
}

int CLevelControl62::Command(unsigned short command, void* data)
{
    if (command == m_drinkPoisoned)
        m_geom->SendCommand(m_geom, REH2_REGISTER_MESSAGE("KampradPoisoned", 27), 0);
    return CLevelControl::Command(command, data);
}

CLevelControl::ECharacterType CLevelControl62::GetCharacterType(REF ref) const
{
    ZGEOM* actor = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (ref == m_doctor)
        return Unscored;
    if (actor)
    {
        MYSTR name(objectName(actor->Parent()));
        if (stristr(name, "Bodyguard"))
            return Enemy;
    }
    return Innocent;
}

bool CLevelControl62::Save(ZSaveGame* save)
{
    return SaveActor(save, m_doctor);
}

bool CLevelControl62::Load(ZLoadGame* load)
{
    return LoadActor(load, m_doctor);
}

void CLevelControl62::MissionCompleted()
{
    CompleteScene("C6-2", "C6-3\\C6-3_Briefing");
}
