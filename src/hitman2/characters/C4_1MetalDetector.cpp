#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\C4_1MetalDetector.cpp"

#include "missionscript.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"

#pragma pack(push, 1)
class CMetalDetector : public CBaseEvent<ZGEOM>
{
public:
    CMetalDetector();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);

    REF m_script;
    unsigned short m_detectWeapon;
    unsigned short m_weaponDetected;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_MetalDetector_ClassInfo(
    "ZGEOM_MetalDetector", sizeof(CMetalDetector), 0, "MetalDetector", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CMetalDetector>::AllocOne);

CMetalDetector::CMetalDetector()
{
    m_detectWeapon = REH2_REGISTER_MESSAGE("DetectWeapon", 35);
    m_weaponDetected = REH2_REGISTER_MESSAGE("WeaponDetected", 36);
}

void CMetalDetector::Init(ZGEOM* geom, DBREAD& input)
{
    m_script = static_cast<REF>(input);
}

void CMetalDetector::Init2()
{
}

bool CMetalDetector::Save(ZSaveGame* save)
{
    return SaveScriptTarget(this, save, m_script);
}

bool CMetalDetector::Load(ZLoadGame* load)
{
    return LoadScriptTarget(this, load, m_script);
}

static inline bool DetectWeapon(ZGEOM* item)
{
    if (!item || !item->IsDerivedFrom(ZItemWeapon::TypeID))
        return false;
    const char* name = objectName(item);
    return !stristr(name, "fiberwire") && !stristr(name, "CloseCombatChloroform")
        && !stristr(name, "GunRuger22Silenced");
}

static inline bool ContainsWeapon(ZItemContainer* container)
{
    if (container->GetContainedItems())
    {
        RefRun it;
        REH2_FOR_EACH_REF(container->GetContainedItems(), it, ref)
        {
            if (DetectWeapon(g_pSysInterface->m_engine->GeomRefToPtr(ref)))
                return true;
        }
    }
    return false;
}

int CMetalDetector::Command(unsigned short command, void* data)
{
    bool detected = false;
    if (command != m_detectWeapon)
        return 0;
    ZGEOM* script = ResolveScriptTarget(m_script);
    if (!script)
        return 0;
    {
        REFTAB32 items;
        m_geom->SendCommand(reinterpret_cast<REF>(data),
            REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 95), &items);
        RefRun it;
        REH2_FOR_EACH_REF(&items, it, ref)
        {
            ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!item)
                continue;
            if (DetectWeapon(item))
            {
                detected = true;
                break;
            }
            if (item->IsDerivedFrom(ZItemContainer::TypeID) && ContainsWeapon(static_cast<ZItemContainer*>(
                    g_pSysInterface->m_engine->GeomRefToPtr(ref))))
            {
                detected = true;
                break;
            }
        }
    }
    if (detected)
        m_geom->SendCommand(script, m_weaponDetected, 0);
    return 0;
}
