#include "engine/geomsbase/baseevent.h"

#pragma pack(push, 1)
class CKeyPressRelay : public CBaseEvent<ZGEOM>
{
public:
    virtual void TimeUpdate();
    virtual void Init(ZGEOM*, DBREAD&);
    void ReadKeyboard();

    int m_key;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_KeyPressRelay_ClassInfo(
    "ZGEOM_KeyPressRelay", sizeof(CKeyPressRelay), 0, "KeyPressRelay", "ZGEOM",
    0, EventType::Init | EventType::TimeUpdate,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CKeyPressRelay>::AllocOne);

void CKeyPressRelay::Init(ZGEOM*, DBREAD&)
{
    m_key = 0;
}

void CKeyPressRelay::TimeUpdate()
{
    ReadKeyboard();
}

void CKeyPressRelay::ReadKeyboard()
{
    m_key = -1;
}
