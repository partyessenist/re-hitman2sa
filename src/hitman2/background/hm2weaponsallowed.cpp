#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\hm2weaponsallowed.cpp"

#include "engine/geomsbase/baseevent.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/reftab.h"

#pragma pack(push, 1)
class ZHM2WeaponsAllowed : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);

    ZHM2WeaponsAllowed();
    virtual ~ZHM2WeaponsAllowed();

    REFTAB* m_weapons;
    unsigned char m_unknown_0076;
    static unsigned short m_pRequestWeaponsAllowed;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_WeaponsAllowed_ClassInfo(
    "ZGEOM_WeaponsAllowed", sizeof(ZHM2WeaponsAllowed), 0, "WeaponsAllowed", "ZGEOM",
    0, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZHM2WeaponsAllowed>::AllocOne);

unsigned short ZHM2WeaponsAllowed::m_pRequestWeaponsAllowed = 0;

ZHM2WeaponsAllowed::ZHM2WeaponsAllowed()
{
    m_weapons = new REFTAB(2);
    m_pRequestWeaponsAllowed = REH2_REGISTER_MESSAGE("MSG_REQUESTWEAPONSALLOWED", 28);
}

ZHM2WeaponsAllowed::~ZHM2WeaponsAllowed()
{
    delete m_weapons;
}

void ZHM2WeaponsAllowed::Init(ZGEOM*, DBREAD& input)
{
    input.GetRefTab(m_weapons);
    if (static_cast<int>(input) && m_owner->m_pBaseGeom->Active())
        m_owner->MakeInactive();
}

int ZHM2WeaponsAllowed::Command(unsigned short message, void* data)
{
    if (message == m_pRequestWeaponsAllowed)
        *static_cast<REFTAB**>(data) = m_weapons;
    return 0;
}

bool ZHM2WeaponsAllowed::Save(ZSaveGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game << *m_weapons;
    return true;
}

bool ZHM2WeaponsAllowed::Load(ZLoadGame* game)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *game >> *m_weapons;
    return true;
}
