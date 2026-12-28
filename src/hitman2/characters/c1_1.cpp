#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\c1_1.cpp"

#include "missioncontrol.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgeom_inline.h"

#pragma pack(push, 1)
class CLevelControl11 : public CLevelControl
{
public:
    virtual void Init(ZBoxPrimitive*, DBREAD&);
    virtual void Init2();
    virtual int Command(unsigned short, void*);
    virtual void FrameUpdate();
    virtual ECharacterType GetCharacterType(REF) const;
    virtual void MissionCompleted();
    virtual void OnHitmanPickupItem(ZItem*);
    virtual void OnHitmanUseItem(ZItem*);
    virtual void OnHitmanChangeClothes(const char*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    bool IsWeaponInHitmanInventory();

    bool m_rifle;
    bool m_postman;
    bool m_fiberWire;
    bool m_run;
    float m_postmanTime;
    ZHITMAN2* m_hitman;
};
#pragma pack(pop)

REGISTER_LEVEL_CONTROL(11);

void CLevelControl11::Init(ZBoxPrimitive* geom, DBREAD& input)
{
    CLevelControl::Init(geom, input);
    m_rifle = false;
    m_postman = false;
    m_fiberWire = false;
    m_run = false;
    m_postmanTime = -1.0f;
    m_hitman = GetPlayer();
    ScalePlayerValues(m_hitman, 2.0f);
}

void CLevelControl11::Init2()
{
    InitScene("C1-1", false);
    if (Difficulty::Get() <= Difficulty::Medium)
        AddItem("GunBeretta92Silenced");
}

void CLevelControl11::FrameUpdate()
{
    CLevelControl::FrameUpdate();
    if (!m_run && m_hitman->HasRunFlag())
    {
        const char* mesh = m_hitman->GetMeshName();
        if (strcmp(mesh, "Hitman2"))
        {
            m_run = true;
            DisplayMissionHint(m_geom, "C1-1/Info/HelpHitmanRunInCostume", REH2_SOURCE_FILE, 75);
        }
    }
    if (m_postmanTime > 0.0f &&
        TIMETYPE::FromSeconds(m_postmanTime).secs < g_pSysInterface->m_frameTime.secs)
    {
        m_postmanTime = -1.0f;
        DisplayMissionHint(m_geom, "C1-1/Info/HelpPostmanNoGun", REH2_SOURCE_FILE, 85);
    }
}

DEFINE_LEVEL_COMMAND(11)

DEFINE_ENEMY_CHARACTER_TYPE(11)

void CLevelControl11::MissionCompleted()
{
    CompleteScene("C1-1", "C0-2\\C0-2__Main");
}

void CLevelControl11::OnHitmanPickupItem(ZItem* item)
{
    ZItemTemplate* type = !item ? 0 : item->GetItemTemplate();
    if (!m_rifle && type && type->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
    {
        int weapon = static_cast<ZItemTemplateWeapon*>(type)->GetWeaponType();
        if (weapon >= ZItemTemplateWeapon::SubMachineGun && weapon <= ZItemTemplateWeapon::RocketLauncher)
        {
            m_rifle = true;
            DisplayMissionHint(m_geom, "C1-1/Info/HelpRifleFirstPickup", REH2_SOURCE_FILE, 138);
        }
    }
}

void CLevelControl11::OnHitmanUseItem(ZItem* item)
{
    if (item)
    {
        ZItemTemplate* type = item->GetItemTemplate();
        if (!m_fiberWire && (!strcmp(objectName(type), "CloseCombatFiberWire") ||
                                  !strcmp(objectName(type), "CloseCombatChloroform")))
        {
            m_fiberWire = true;
            m_geom->SendCommand(REH2_REGISTER_MESSAGE("helpfiberwirechloroform", 160), 0, 0);
        }
    }
}

void CLevelControl11::OnHitmanChangeClothes(const char* clothes)
{
    if (!m_postman && !strcmp(clothes, "Postman_HMas"))
    {
        m_postman = true;
        DisplayMissionHint(m_geom, "C1-1/Info/HelpPostmanOutfit", REH2_SOURCE_FILE, 169);
        if (IsWeaponInHitmanInventory())
            m_postmanTime = (g_pSysInterface->m_frameTime.secs + 4096) * (1.0f / 1024.0f);
    }
    SetSceneGeomRef("rPlayerTime", m_geom, CCOM_TYPE_REF);
}

bool CLevelControl11::IsWeaponInHitmanInventory()
{
    REFTAB* items;
    m_geom->SendCommand(m_hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST2", 184), &items);
    if (items)
    {
        RefRun it;
        REH2_FOR_EACH_REF(items, it, ref)
        {
            ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
            {
                int weapon = static_cast<ZItemWeapon*>(item)->GetWeaponTemplate()->GetWeaponType();
                if (weapon >= ZItemTemplateWeapon::Pistol && weapon <= ZItemTemplateWeapon::RocketLauncher)
                    return true;
            }
        }
    }
    return false;
}

bool CLevelControl11::Save(ZSaveGame* save)
{
    if (!CLevelControl::Save(save))
        return false;
    *save << m_postman;
    *save << m_rifle;
    *save << m_fiberWire;
    *save << m_run;
    *save << m_postmanTime;
    return true;
}

bool CLevelControl11::Load(ZLoadGame* load)
{
    if (!CLevelControl::Load(load))
        return false;
    *load >> m_postman;
    *load >> m_rifle;
    *load >> m_fiberWire;
    *load >> m_run;
    *load >> m_postmanTime;
    m_hitman = GetPlayer();
    return true;
}
