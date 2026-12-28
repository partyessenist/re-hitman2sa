#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\penetrate.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/hitinfo.h"

#pragma pack(push, 1)
class CPenetrate : public CBaseEvent<ZSTDOBJ>
{
public:
    virtual void Init(ZSTDOBJ*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Load(ZLoadGame*);
    void ReadInput(DBREAD&);

    unsigned int m_ammoMask;
    static unsigned short s_msgCanPenetrate;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZSTDOBJ_Penetrate_ClassInfo(
    "ZSTDOBJ_Penetrate", sizeof(CPenetrate), 0, "Penetrate", "ZSTDOBJ",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CPenetrate>::AllocOne);

unsigned short CPenetrate::s_msgCanPenetrate;

void CPenetrate::ReadInput(DBREAD& input)
{
    m_ammoMask = input;
    s_msgCanPenetrate = REH2_REGISTER_MESSAGE("CanPenetrate", 27);
}

void CPenetrate::Init(ZSTDOBJ*, DBREAD& input)
{
    ReadInput(input);
}

int CPenetrate::Command(unsigned short message, void* data)
{
    if (message == s_msgCanPenetrate)
    {
        SPenetrationQuery* query = static_cast<SPenetrationQuery*>(data);
        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(query->weapon);
        unsigned int ammo = (1 << weapon->GetWeaponTemplate()->GetAmmoTemplate(0)->GetAmmoType());
        if (m_ammoMask & ammo)
            query->allowed = true;
    }
    return 0;
}

bool CPenetrate::Load(ZLoadGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    return true;
}
