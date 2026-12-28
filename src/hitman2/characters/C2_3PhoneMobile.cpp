#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\C2_3PhoneMobile.cpp"

#include "missionscript.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"

#pragma pack(push, 1)
class CPhoneMobile : public CBaseEvent<ZGEOM>
{
public:
    CPhoneMobile();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);

    REF m_script;
    unsigned short m_useMobile;
    unsigned short m_scriptPage;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_PhoneMobile_ClassInfo(
    "ZGEOM_PhoneMobile", sizeof(CPhoneMobile), 0, "PhoneMobile", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CPhoneMobile>::AllocOne);

CPhoneMobile::CPhoneMobile()
{
    m_useMobile = REH2_REGISTER_MESSAGE("MSG_USEMOBILE", 33);
    m_scriptPage = REH2_REGISTER_MESSAGE("MSG_SCRIPTPAGE", 34);
}

void CPhoneMobile::Init(ZGEOM* geom, DBREAD& input)
{
    m_script = static_cast<REF>(input);
    SetSceneGeomRef("rPhoneMobile", m_geom);
}

void CPhoneMobile::Init2()
{
}

bool CPhoneMobile::Save(ZSaveGame* save)
{
    return SaveScriptTarget(this, save, m_script);
}

bool CPhoneMobile::Load(ZLoadGame* load)
{
    return LoadScriptTarget(this, load, m_script);
}

int CPhoneMobile::Command(unsigned short command, void* data)
{
    if (command == m_useMobile)
    {
        ZGEOM* script = ResolveScriptTarget(m_script);
        if (script)
            m_geom->SendCommand(script, m_scriptPage, 0);
    }
    return 0;
}
