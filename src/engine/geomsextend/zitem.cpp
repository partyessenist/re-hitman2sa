#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zitem.cpp"

#include "engine/system/actionmapdefinition.h"
#include "engine/system/module_debug.h"
#include "engine/geomsbase/eventtype.h"
#include "zitem.h"
#include "itemvelocity.h"
#include "engine/geomsbase/zparticle_inline.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/zbasegeom_command.h"
#include "zlnkwhands.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/geomresourceid.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/sysmemnew.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/geomrefs.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/zstdlib/dblk_inline.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zgeom_init.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/eventsbase/action.h"
#include "engine/audio/soundset_inline.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/geomsextend/zctrliklnkobj.h"
#include "engine/geomsextend/ziklnkobj.h"

#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include "engine/geomsbase/geomcenter.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zcollisionbase.h"

#pragma pack(push, 1)
class ZItemState : public CBaseEvent<ZGEOM>
{
public:
    ZItemState();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    virtual int Command(unsigned short command, void* data);
    virtual void End();
    virtual void Init(ZGEOM* geom, DBREAD& input);
    virtual void SetItemGeometry(ZItemTemplate* info, ZItem* item);
    virtual void GetItemSettings(CCom* params);
    virtual ZGEOM* GetUseGeom(ZItem* item);
    virtual bool IsMain();
    virtual unsigned int GetSound() const;
    virtual void EnableCamera(ZCAMERA* camera);
    void ReadInput(DBREAD& input);

    unsigned short m_create;
    unsigned short m_setState;
    unsigned short m_getAnimName;
    SREF m_soundObject;
    int m_stateMask;
    // These names and destination indices follow the state input declaration.
    enum Destination { ITEM, PARENT, OWNER, ROOT };
    Destination m_destination;
    float m_activateDelay;
    float m_deactivateTime;
    MYSTR m_animName;
    REF m_useGeom;
    unsigned int m_sound;
    bool m_isMain;
    bool m_reuseStateGeom;
    bool m_autoRemove;
    bool m_keepSoundInItem;
    bool m_onlyVisible;
};

class ZItemStateProjectile : public ZItemState
{
public:
    virtual ZGEOM* GetUseGeom(ZItem* item);
};

class ZItemStateCartridge : public ZItemState
{
public:
    virtual ZGEOM* GetUseGeom(ZItem* item);
};
#pragma pack(pop)

__declspec(dllexport) ZGEOMCLASSINFO ZItemTemplate_ClassInfo("ZItemTemplate", sizeof(ZItemTemplate), "ZGROUP", ZItemTemplate::TypeID, 0, 0,
    ZGEOMAllocator<ZItemTemplate>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemTemplateWeapon_ClassInfo("ZItemTemplateWeapon", sizeof(ZItemTemplateWeapon), "ZItemTemplate", ZItemTemplateWeapon::TypeID, 0, 0,
    ZGEOMAllocator<ZItemTemplateWeapon>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemTemplateAmmo_ClassInfo("ZItemTemplateAmmo", sizeof(ZItemTemplateAmmo), "ZItemTemplate", ZItemTemplateAmmo::TypeID, 0, 0,
    ZGEOMAllocator<ZItemTemplateAmmo>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemTemplateContainer_ClassInfo("ZItemTemplateContainer", sizeof(ZItemTemplateContainer), "ZItemTemplate", ZItemTemplateContainer::TypeID, 0, 0,
    ZGEOMAllocator<ZItemTemplateContainer>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItem_ClassInfo("ZItem", sizeof(ZItem), "ZGROUP", ZItem::TypeID, 0, 0,
    ZGEOMAllocator<ZItem>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemWeapon_ClassInfo("ZItemWeapon", sizeof(ZItemWeapon), "ZItem", ZItemWeapon::TypeID, 0, 0,
    ZGEOMAllocator<ZItemWeapon>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemButton_ClassInfo("ZItemButton", sizeof(ZItemButton), "ZItem", ZItemButton::TypeID, 0, 0,
    ZGEOMAllocator<ZItemButton>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemAmmo_ClassInfo("ZItemAmmo", sizeof(ZItemAmmo), "ZItem", ZItemAmmo::TypeID, 0, 0,
    ZGEOMAllocator<ZItemAmmo>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO ZItemContainer_ClassInfo("ZItemContainer", sizeof(ZItemContainer), "ZItem", ZItemContainer::TypeID, 0, 0,
    ZGEOMAllocator<ZItemContainer>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ItemState_ClassInfo(
    "ZGEOM_ItemState", sizeof(ZItemState), 0, "ItemState", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command | 0x80 | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZItemState>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ItemStateProjectile_ClassInfo(
    "ZGEOM_ItemStateProjectile", sizeof(ZItemStateProjectile), 0, "ItemStateProjectile", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command | 0x80 | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZItemStateProjectile>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ItemStateCartridge_ClassInfo(
    "ZGEOM_ItemStateCartridge", sizeof(ZItemStateCartridge), 0, "ItemStateCartridge", "ZGEOM",
    0, EventType::Init | EventType::End | EventType::Command | 0x80 | RoutCase::InitWhenInactive,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<ZItemStateCartridge>::AllocOne);

static const char* pszItemTemplateParameters =
    "enum Hands={IH_NONE,IH_ONEHANDED,IH_TWOHANDED};"
    "enum Size={Small,Large};"
    "ZGEOMREF rInventoryPicture;"
    "ZGEOMREF rPointerPicture;"
    "ZGEOMREF rPointerContextPicture;"
    "MaterialRef rMaterial;";

static const char* pszItemTemplateWeaponParameters =
    "enumbits Operation={Manual,Semiauto,Fullauto,Fullauto3};"
    "enum Type={Pistol,Revolver,SubMachineGun,MachineGun,Rifle,PumpGun,ShotGun,RocketLauncher,Knife,Piano,Other,Grenade};"
    "ZGEOMREFTAB AmmoTemplates;"
    "int32 ShotsPerMagazine=0;"
    "float MuzzleVelocity(m/s)=600.0f;"
    "float Precision(deg)=0.0f;"
    "float NearRange(m)=50.0f;"
    "float FarRange(m)=1000.0f;"
    "float DamageMul=1.0f;"
    "float Impact=1.0f;"
    "float ShotsPerMinute=600;"
    "bool CanFireProjectiles=true;"
    "bool CanHoldMagazines=true;"
    "bool Scope=false;"
    "ZGEOMREFTAB WeaponParts;"
    "ZGEOMREF WeaponFlash;"
    "sndsetref SoundSet;"
    "int32 PitchChange;";

static const char* pszItemTemplateAmmoParameters =
    "int32 ProjectilesPerMagazine=10;"
    "float NearDamage;"
    "float FarDamage;"
    "enum Type={NONE,DART,PISTOL,SMG,556,762,MG,MAGNUM,SNIPER,SHOTGUN,50,22,DOSAGE};"
    "ZGEOMREF Projectile;"
    "ZGEOMREF Cartridge;"
    "int32 ProjPerShot=1;";

static const char* pszItemTemplateContainerParameters =
    "ZGEOMREFTAB ValidItems;";

static const char* pszStateParameters =
    "enumbits State={IS_NORMAL,IS_HIDE,IS_SHOW,IS_ACTIVATE,IS_ACTIVATE2,IS_EXTRA1,IS_EXTRA2};"
    "bool bIsMain;"
    "enum lDestination={ITEM,PARENT,OWNER,ROOT};"
    "double fActivateDelay=0;"
    "double fDeactivateTime=0;"
    "bool bReuseStateGeom=true;"
    "bool bAutoRemove=true;"
    "char* pAnimName;"
    "ZGEOMREF rUseGeom;"
    "sndref Sound;"
    "BOOL KeepSoundInItem=FALSE;"
    "bool bOnlyVisible=false;";

SInputActionDefinition ZActionMapActionsFireShot2Control[] = {
    {"MenuUp", ActionActivation::Tap, "GC_RIGHT1", "0", 0, 0, 0},
    {"MenuDown", ActionActivation::Tap, "GC_RIGHT2", "0", 0, 0, 0},
    {"Fire", ActionActivation::Hold, "GC_CROSS", "0", 0, 0, 0},
    {"Reload", ActionActivation::Hold, "GC_TRIANGLE", "0", 0, 0, 0},
    {"Chamber", ActionActivation::Hold, "GC_CIRCLE", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(FireShot2Control, false)

// StateNotify stores the state number as the REFTAB key and the geometry
// reference in the next word. The record name is provisional.
struct ItemStateEntry
{
    ITEMSTATE state;
    REF geomRef;

    static ItemStateEntry* FromRef(REF* ref)
    {
        return reinterpret_cast<ItemStateEntry*>(ref);
    }

    ZGEOM* Resolve() const
    {
        return g_pSysInterface->m_engine->GeomRefToPtr(geomRef);
    }

    ZGEOM* ResolveOrRemove(REFTAB* const& states, RefRun& it) const
    {
        ZGEOM* geom = Resolve();
        if (!geom)
            states->RunDelRef(&it);
        return geom;
    }
};

// The name table has one more entry than the seven editable state bits.
static const ITEMSTATE IS_LASTITEM = static_cast<ITEMSTATE>(IS_EXTRA2 + 1);

inline const char* __fastcall ItemStateToString(ITEMSTATE state)
{
    switch (state)
    {
    case IS_NORMAL: return "IS_NORMAL";
    case IS_HIDE: return "IS_HIDE";
    case IS_SHOW: return "IS_SHOW";
    case IS_ACTIVATE: return "IS_ACTIVATE";
    case IS_ACTIVATE2: return "IS_ACTIVATE2";
    case IS_EXTRA1: return "IS_EXTRA1";
    case IS_EXTRA2: return "IS_EXTRA2";
    case IS_LASTITEM: return "IS_LASTITEM";
    default: return "Unknown state";
    }
}

ZItemTemplate::ZItemTemplate(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    m_hands = IH_NONE;
    m_size = Small;
    m_inventoryPicture = 0;
    m_pointerPicture = 0;
    m_pointerContextPicture = 0;
    m_states = new REFTAB(16, sizeof(ItemStateEntry) / sizeof(REF) - 1);
    m_setStateMsg = REH2_REGISTER_MESSAGE("MSG_ITEMSETSTATE", 352);
    m_getAnimNameMsg = REH2_REGISTER_MESSAGE("MSG_ITEMGETANIMNAME", 353);
    m_material = 0;
}

ZItemTemplate::~ZItemTemplate()
{
    if (m_states)
        delete m_states;
}

void ZItemTemplate::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->Get(reinterpret_cast<int*>(&m_hands), 1);
    block->Get(&m_size, 1);
    block->Get(&m_inventoryPicture, 1);
    block->Get(&m_pointerPicture, 1);
    block->Get(&m_pointerContextPicture, 1);
    ReadOptionalSoundRef(block, m_material);
    block->NextBlock();
}

bool ZItemTemplate::Save(ZSaveGame* game)
{
    ZGROUP::Save(game);
    *game << *m_states;
    *game << (int)m_hands;
    return true;
}

bool ZItemTemplate::Load(ZLoadGame* game)
{
    ZGROUP::Load(game);
    *game >> *m_states;
    int hands;
    *game >> hands;
    m_hands = (ITEMHANDS)hands;
    return true;
}

void ZItemTemplate::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    if (source->IsDerivedFrom(ZItemTemplate::TypeID))
    {
        const ZItemTemplate* item = static_cast<const ZItemTemplate*>(source);
        m_hands = item->m_hands;
        m_size = item->m_size;
        m_inventoryPicture = item->m_inventoryPicture;
        m_pointerPicture = item->m_pointerPicture;
        m_pointerContextPicture = item->m_pointerContextPicture;
        m_material = item->m_material;
    }
}

void ZItemTemplate::ClassInit()
{
    if (!(m_pBaseGeom->Control() & BaseGeomControl::Inactive))
        delete this;
}

ZItem* ZItemTemplate::CreateItem(ZGROUP* parent)
{
    const char* type = GetItemClassName();
    ZGEOMCLASSINFO* info = static_cast<ZGEOMCLASSINFO*>(
        g_pSysInterface->m_engine->GetClassInfo(type, CIT_GeomClass));
    unsigned int classId = info->Type();
    ZItem* item = static_cast<ZItem*>(
        parent->CreateResourceGeom(objectName(this), GeomResourceId::Item, classId, false, true));
    if (item)
    {
        item->SetItemTemplate(g_pSysInterface->m_engine->GeomPtrToRef(this));
        item->ClassInit();
        item->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
        item->CallEvents(EventType::Init, 0, 0, 0);
        item->ClassInit2();
        item->CallEvents(EventType::Init2, 0, 0, 0);
    }
    return item;
}

REFTAB* ZItemTemplate::GetAvailableStates() const
{
    MYSTR text;
    int mask = 0;
    REFTAB* result = new REFTAB(32, 0);
    if (m_states)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_states, it, state)
        {
            if (!(mask & (1 << state)))
            {
                mask |= 1 << state;
                result->Add(state);
            }
        }
    }
    return result;
}

bool ZItemTemplate::CheckStateExists(ITEMSTATE state, const char* name)
{
    if (m_states)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_states, it, ref)
        {
            ItemStateEntry* entry = ItemStateEntry::FromRef(ref);
            if (entry->state == state)
            {
                if (!name)
                    return true;
                ZGEOM* geom = entry->Resolve();
                if (geom && !stricmp(name, objectName(geom)))
                    return true;
            }
        }
    }
    return false;
}

static inline void CallItemState(ZGEOM* geom, void* data, const unsigned short& message)
{
    ZEventBase* event = geom->FindEvent("ItemState*");
    unsigned int control = geom->m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized;
    geom->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    if (event)
        event->Call(EventType::Command, data, message);
    geom->m_pBaseGeom->SetControl(control, BaseGeomControl::EventsInitialized);
}

void ZItemTemplate::SetStates(CCom* params)
{
    int state;
    params->GetVal("lState", &state);
    if (m_states)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_states, it, ref)
        {
            ItemStateEntry* entry = ItemStateEntry::FromRef(ref);
            if (state != entry->state)
                continue;
            ZGEOM* geom = entry->ResolveOrRemove(m_states, it);
            if (geom)
                CallItemState(geom, params, m_getAnimNameMsg);
        }
    }
}

void ZItemTemplate::SetStateGeometry(ZItem* item, ZGEOM* geom)
{
    CallItemState(geom, item, m_setStateMsg);
}

void ZItemTemplate::FindStateGeoms(REFTAB* result, ITEMSTATE state, const char* name)
{
    if (m_states)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_states, it, ref)
        {
            ItemStateEntry* entry = ItemStateEntry::FromRef(ref);
            if (state == entry->state)
            {
                ZGEOM* geom = entry->ResolveOrRemove(m_states, it);
                if (geom && (!name || !striwcmp(objectName(geom), name)))
                    result->Add(entry->geomRef);
            }
        }
    }
}

static inline ZGEOM* FindItemPosition(ZItemTemplate* item, const char* name)
{
    ZGEOM* geom = item->FindGeom(name, 0);
    return geom ? geom : item;
}

ZGEOM* ZItemTemplate::GetMainPos()
{
    return FindItemPosition(this, "PosBox_Hand");
}

ZGEOM* ZItemTemplate::GetCenterPos()
{
    return FindItemPosition(this, "PosBox_Center");
}

ZGEOM* ZItemTemplate::GetCameraPos()
{
    return FindGeom("PosBox_Camera", 0);
}

void ZItemTemplate::FindMainState(REFTAB* result)
{
    if (m_states)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_states, it, ref)
        {
            ItemStateEntry* entry = ItemStateEntry::FromRef(ref);
            ZGEOM* geom = entry->ResolveOrRemove(m_states, it);
            if (geom)
            {
                ZItemState* event = static_cast<ZItemState*>(geom->FindEvent("ItemState*"));
                if (event && event->IsMain())
                    result->Add(entry->geomRef);
            }
        }
    }
}

void ZItemTemplate::StateNotify(ZGEOM* geom, int mask)
{
    for (int state = IS_NORMAL; state != IS_LASTITEM; ++state)
    {
        if (mask & 1)
        {
            REF* ref = m_states->Add(state);
            *ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
        }
        mask >>= 1;
        if (!mask)
            break;
    }
}

REF ZItemTemplate::GetInventoryPicture() const
{
    return m_inventoryPicture;
}

void ZItemTemplate::SetInventoryPicture(REF ref)
{
    m_inventoryPicture = ref;
}

REF ZItemTemplate::GetPointerPicture() const
{
    return m_pointerPicture;
}

REF ZItemTemplate::GetPointerContextPicture() const
{
    return m_pointerContextPicture;
}

unsigned int ZItemTemplate::GetMaterial()
{
    return m_material;
}

bool ZItemTemplate::ModifyState(CCom*)
{
    return true;
}

ZItem::ZItem(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
    m_state = IS_NORMAL;
    m_owner = 0;
    m_template = 0;
    m_main = 0;
    m_deactivate = new LINKSORTREFTAB(8, 0);
    m_activate = new LINKSORTREFTAB(8, 0);
    m_autoRemoveGeoms = new REFTAB(8, 0);
    m_reusableGeoms = new REFTAB(8, 0);
    m_setState = REH2_REGISTER_MESSAGE("MSG_ITEMSETSTATE", 690);
    m_availableStates = REH2_REGISTER_MESSAGE("MSG_GETAVAILABLESTATES", 691);
    m_setItem = REH2_REGISTER_MESSAGE("MSG_SetItem", 692);
}

ZItem::~ZItem()
{
    if (m_autoRemoveGeoms)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_autoRemoveGeoms, it, entry)
            delete g_pSysInterface->m_engine->GeomRefToPtr(*entry);
    }
    delete m_reusableGeoms;
    delete m_autoRemoveGeoms;
    delete m_activate;
    delete m_deactivate;
}

void ZItem::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->Get(&m_template, 1);
    block->NextBlock();
}

void ZItem::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    if (source->IsDerivedFrom(ZItem::TypeID))
    {
        const ZItem* item = static_cast<const ZItem*>(source);
        m_template = item->m_template;
        m_owner = item->m_owner;
    }
}

bool ZItem::Save(ZSaveGame* save)
{
    ZGROUP::Save(save);
    unsigned int state = m_state;
    *save << state << m_template << m_owner << m_main;
    *save << *m_autoRemoveGeoms << *m_reusableGeoms;
    *save << *m_activate << *m_deactivate;
    return true;
}

bool ZItem::Load(ZLoadGame* load)
{
    ZGROUP::Load(load);
    unsigned int state;
    *load >> state >> m_template >> m_owner >> m_main;
    m_state = (ITEMSTATE)state;
    *load >> *m_autoRemoveGeoms >> *m_reusableGeoms;
    *load >> *m_activate >> *m_deactivate;
    return true;
}

inline ZROOM* ZItem::FindAttachRoom(ZBaseGeom* geom)
{
    if (geom->Control() & BaseGeomControl::AutoRoomAssign)
    {
        SBaseGeomRoomList* rooms = geom->GetRoomList();
        return rooms && rooms->Count() ? rooms->GetRoomNr(0) : 0;
    }
    float matrix[9], center[3], size[3];
    mreset(matrix);
    REH2_READ_GEOM_BOX(geom, center, size);
    geom->GetRootMatPos(matrix, center);
    ZROOM* list[64];
    return g_pSysInterface->m_renderer->m_collision->GetInnerRoomsLst(
        list, list + 64, matrix, center, size) ? list[0] : 0;
}

// Direct lookup. Preserve separate virtual GetItemTemplate calls.
static inline ZItemTemplate* ItemTemplateFromRef(const REF& ref)
{
    return static_cast<ZItemTemplate*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

void ZItem::ClassInit2()
{
    ZGEOM::ClassInit2();
    InitPickup();
    // Earlier zitem.cpp lines 810 and 816 distinguish a missing item
    // group from a mismatched template before deleting the item.
    if (!GetItemTemplate())
    {
        static_cast<char*>(CalcTotalName(true));
        delete this;
        return;
    }
    if (!VerifyItemTemplate(GetItemTemplate()))
    {
        static_cast<char*>(CalcTotalName(true));
        delete this;
        return;
    }

    CCom params;
    params.SetVal("lState", m_state);
    ClassCommand(m_setState, &params);
    ZItemTemplate* info = ItemTemplateFromRef(m_template);
    RefRun it;
    if (m_activate)
    {
        REH2_FOR_EACH_REF_PTR(m_activate, it, entry)
        {
            ZItemState* state = static_cast<ZItemState*>(ResolveReference(*entry));
            ZGEOM* geom = state->m_geom;
            m_activate->RunDelRef(&it);
            if (info)
                info->SetStateGeometry(this, geom);
        }
    }
    SetItemOwner(m_owner, 0, true);
    EnableItemFrameUpdate();
}

void ZItem::EnableItemFrameUpdate()
{
    EnableClassCall(EventType::FrameUpdate, 0);
}

void ZItem::DisableItemFrameUpdate()
{
    DisableClassCall(EventType::FrameUpdate);
}

void ZItem::GetItemRootTM(float* matrix, float* position)
{
    GetMainItemRootTM(matrix, position);
    ZGEOM* main = GetMain();
    if (main)
    {
        float transform[9], offset[3];
        tmat(transform, main->m_pBaseGeom->Mat());
        mmmul(transform, matrix);
        vmmul(offset, main->m_pBaseGeom->Pos(), transform);
        mcpy(matrix, transform);
        vsub(position, offset);
    }
}

void ZItem::GetMainItemRootTM(float* matrix, float* position)
{
    if (m_pBaseGeom->Control() & BaseGeomControl::OwnerDraw)
    {
        ZGEOM* owner = GetItemOwner();
        ZBaseGeom* geometry = m_pBaseGeom;
        if (owner->IsDerivedFrom(ZItemContainer::TypeID))
        {
            ZItem* parent = static_cast<ZItem*>(owner);
            owner = parent->GetItemOwner();
            geometry = parent->m_pBaseGeom;
        }
        if (!static_cast<ZLNKOBJ*>(owner)->GetAttachedGeomMatPos(geometry, matrix, position))
        {
            mreset(matrix);
            vset(position, 0.0f, 0.0f, 0.0f);
        }
        owner->GetRootMatPos(matrix, position);
    }
    else
    {
        GetMainMatPos(matrix, position);
        GetRootMatPos(matrix, position);
    }
}

void ZItem::UpdateActivate()
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    ZItemTemplate* info = ItemTemplateFromRef(m_template);
    if (m_activate)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_activate, it, entry)
        {
            ZItemState* state = static_cast<ZItemState*>(ResolveReference(*entry));
            ZGEOM* geom = state->m_geom;
            // Both platforms read this activation entry through the other table.
            if (now.secs < TIMETYPE::FromSeconds(m_deactivate->GetSort(entry)).secs)
                break;
            m_activate->RunDelRef(&it);
            if (info)
                info->SetStateGeometry(this, geom);
        }
    }
}

void ZItem::UpdateDeactivate()
{
    TIMETYPE now = g_pSysInterface->m_frameTime;
    if (m_deactivate)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_deactivate, it, entry)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
            if (!geom)
                m_deactivate->RunDelRef(&it);
            else
            {
                if (now.secs < TIMETYPE::FromSeconds(m_deactivate->GetSort(entry)).secs)
                    break;
                m_reusableGeoms->RemoveIfExists(*entry);
                m_autoRemoveGeoms->RemoveIfExists(*entry);
                m_deactivate->RunDelRef(&it);
                delete geom;
            }
        }
    }
}

void ZItem::ClassFrameUpdate()
{
    UpdateDeactivate();
    UpdateActivate();
    if (!m_deactivate->Count() && !m_activate->Count())
        DisableItemFrameUpdate();
}

bool ZItem::RemoveItemFromOwner()
{
    ZGEOM* owner = GetItemOwner();
    if (owner && owner->IsDerivedFrom(ZLNKWHANDS::TypeID))
    {
        ZLNKWHANDS* hands = static_cast<ZLNKWHANDS*>(owner);
        if (hands->GetRHandItem() == this)
        {
            hands->SlipRHandItem();
            return true;
        }
        if (hands->GetLHandItem() == this)
        {
            hands->SlipLHandItem();
            return true;
        }
        owner->SendCommand(REH2_REGISTER_MESSAGE("MSG_REMOVEITEMFROMINVENTORY", 965),
            (void*)g_pSysInterface->m_engine->GeomPtrToRef(this), 0);
    }
    return false;
}

REF ZItem::SetItemOwner(REF ref, ZGROUP* parent, bool notify)
{
    if (m_owner != ref && (m_pBaseGeom->Control() & BaseGeomControl::OwnerDraw))
    {
        if (m_owner)
            g_pSysInterface->m_engine->GeomRefToPtr(m_owner);
        ModuleDebugBreak();
    }
    REF old = m_owner;
    if (old && old == ref)
        return old;
    ZGEOM* previous = g_pSysInterface->m_engine->GeomRefToPtr(old);
    ZGEOM* owner = 0;
    if (ref)
    {
        owner = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!owner)
            ref = 0;
    }
    if (notify && owner != previous)
    {
        if (previous)
            previous->SendCommand(REH2_REGISTER_MESSAGE("MSG_REMOVEITEMFROMINVENTORY", 1015),
                (void*)g_pSysInterface->m_engine->GeomPtrToRef(this), 0);
        if (owner)
        {
            REF item = g_pSysInterface->m_engine->GeomPtrToRef(this);
            owner->SendCommand(REH2_REGISTER_MESSAGE("MSG_ADDITEMTOINVENTORY", 1020),
                (void*)item, 0);
            if (!g_pSysInterface->m_engine->GeomRefToPtr(item))
                return old;
        }
    }
    m_owner = ref;
    ZGROUP* current = static_cast<ZGROUP*>(Parent());
    if (!parent)
        parent = current;
    if (!parent)
        parent = static_cast<ZGROUP*>(Parent());
    if (parent->m_pBaseGeom->Control() & BaseGeomControl::DynamicMask)
    {
        if (m_pBaseGeom->Control() & BaseGeomControl::Dynamic)
        {
            m_pBaseGeom->SetAutoRoomAssign(false);
            m_pBaseGeom->MakeDynamic(false);
        }
        if (!owner || !owner->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            parent->AttachGeom(this, false, true);
    }
    else
    {
        if (!owner || !owner->IsDerivedFrom(ZIKLNKOBJ::TypeID))
            parent->AttachGeom(this, false, true);
        if (!(m_pBaseGeom->Control() & BaseGeomControl::Dynamic))
            m_pBaseGeom->MakeDynamic(true);
        m_pBaseGeom->SetAutoRoomAssign(true);
    }
    if (!GetItemOwner() && GetItemTemplate()->GetItemHands())
        EnablePickup(true);
    else
        EnablePickup(false);
    return old;
}

CAction* ZItem::GetAction(unsigned int type)
{
    CAction* action = static_cast<CAction*>(FindEvent("Action"));
    if (!action)
        return 0;
    return action->FindAction(0, 0, (EActionType)type, 0);
}

// Default priorities also present in the packed _Pickup and _Place slots.
enum
{
    PickupPriority = 200,
    PlacePriority = 150
};

void ZItem::InitPickup()
{
    if (m_template)
    {
        char label[256];
        const char* name = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Items/ShortNames", objectName(GetItemTemplate()));
        g_pSysInterface->BeforeFormat()->SPrintF(label,
            g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "Pickup"), name);
        CAction* action = GetAction(ACTION_TYPE_PICKUP);
        if (!action)
        {
            action = GetAction(ACTION_TYPE_PICKUP_SLOT);
            if (!action)
            {
                action = static_cast<CAction*>(AddEventRunTime("ZGEOM_Action", 0));
                action->Call(EventType::Init, this, 0);
            }
            int priority = PickupPriority;
            if (IsDerivedFrom(ZItemWeapon::TypeID))
                priority = 215 - static_cast<ZItemTemplateWeapon*>(GetItemTemplate())->GetWeaponType();
            else
            {
                if (IsDerivedFrom(ZItemAmmo::TypeID))
                    priority = 205;
                ZItemTemplate* info = GetItemTemplate();
                bool both = info->GetItemHands() == IH_TWOHANDED;
                bool large = info->GetItemSize() == ZItemTemplate::Large;
                if (both)
                    priority -= 5;
                if (large)
                    priority -= 5;
            }
            action->Initialize(label, label, ACTION_TYPE_PICKUP, 0, 0, priority, 0, 0);
        }
        else
            action->SetNames(label, label);
        action->Hide();
    }
}

void ZItem::EnablePickup(bool enable)
{
    if (m_template)
    {
        ZItemTemplate* info = ItemTemplateFromRef(m_template);
        if (info->GetItemHands())
        {
            CAction* action = GetAction(ACTION_TYPE_PICKUP);
            if (enable)
                action->Show();
            else
                action->Hide();
        }
    }
}

static inline ZGEOM* ResolveItemGeom(const REF& ref)
{
    if (!ref)
        return 0;
    return g_pSysInterface->m_engine->GeomRefToPtr(ref);
}

ZGEOM* ZItem::GetItemOwner()
{
    return ResolveItemGeom(m_owner);
}

REF ZItem::SetItemTemplate(REF ref)
{
    REF old = m_template;
    if (ref)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (!geom || !geom->IsDerivedFrom(ZItemTemplate::TypeID))
            ref = 0;
    }
    // Earlier Windows logs the missing template and item name at line 1080.
    if (!g_pSysInterface->m_engine->GeomRefToPtr(ref))
        static_cast<char*>(CalcTotalName(true));
    DeleteReferencedGeoms(m_autoRemoveGeoms);
    m_autoRemoveGeoms->Clear();
    m_template = ref;
    SetState(IS_NORMAL, 0);
    return old;
}

ZItemTemplate* ZItem::GetItemTemplate() const
{
    return ItemTemplateFromRef(m_template);
}

// These tests require the exact registered type.
static inline bool IsExactTemplate(const ZItemTemplate* info, unsigned int type)
{
    return info->m_classInfo->Type() == type;
}

bool ZItem::VerifyItemTemplate(const ZItemTemplate* info) const
{
    if (!info)
        return false;
    return IsExactTemplate(info, ZItemTemplate::TypeID);
}

REF ZItem::SetMain(REF ref)
{
    REF old = m_main;
    m_main = ref;
    return old;
}

ZGEOM* ZItem::GetMain()
{
    return ResolveItemGeom(m_main);
}

void ZItem::GetMainMatPos(float* matrix, float* position)
{
    ZGEOM* main = GetMain();
    if (!main)
    {
        mreset(matrix);
        vset(position, 0.0f, 0.0f, 0.0f);
    }
    else
        main->m_pBaseGeom->GetMatPos(matrix, position);
}

void ZItem::Place(const float* matrix, const float* position)
{
    ZGEOM* main = GetMain();
    if (main)
    {
        float local[9], transform[9], offset[3], origin[3];
        vcpy(origin, position);
        main->m_pBaseGeom->GetMatPos(local, offset);
        tmat(transform, local);
        mcpy(local, matrix);
        mmmul(transform, local);
        vmmul(offset, transform);
        vsub(origin, offset);
        SetMatPos(transform, origin);
    }
}

ZGEOM* ZItem::GetMarkedGeom(const char* name)
{
    if (m_reusableGeoms)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_reusableGeoms, it, entry)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
            if (!geom)
                m_reusableGeoms->RunDelRef(&it);
            else if (!stricmp(objectName(geom), name))
            {
                m_autoRemoveGeoms->RemoveIfExists(*entry);
                m_deactivate->RemoveIfExists(*entry);
                m_reusableGeoms->RunDelRef(&it);
                return geom;
            }
        }
    }
    return 0;
}

void ZItem::AddDeactivate(REF ref, TIMETYPE time)
{
    EnableItemFrameUpdate();
    float ticks = (float)time.secs;
    m_deactivate->AddSort(ref, ticks * (1.0f / 1024.0f), 0);
}

void ZItem::AddActivate(ZItemState* state, TIMETYPE time)
{
    EnableItemFrameUpdate();
    m_activate->AddSort(ConvPtr(state), time.secs * (1.0f / 1024.0f), 0);
}

ZBaseGeom* ZItem::Clear(const char* type)
{
    if (!type)
    {
        DeleteGroupChildren(this);
        return 0;
    }
    DeleteGroupChildren(this);
    CreateGeom("NewObject", type, false, true);
    return m_first;
}

// Only reactivating the weapon resets its muzzle effects.
static inline bool UpdateItemActivity(ZItem* item, ITEMSTATE state)
{
    if (state == IS_HIDE)
    {
        if (item->m_pBaseGeom->Active())
            item->MakeInactive();
    }
    else if (!item->m_pBaseGeom->Active())
    {
        item->MakeActive();
        return true;
    }
    return false;
}

static inline bool UnhideAndCheckState(ZItem* item, ITEMSTATE state)
{
    item->Hide(false);
    return state == item->m_state;
}

bool ZItem::SetState(ITEMSTATE state, CCom* data)
{
    if (UnhideAndCheckState(this, state))
        return true;
    UpdateItemActivity(this, state);
    ZItemTemplate* info = ItemTemplateFromRef(m_template);
    if (info && info->CheckStateExists(state, 0))
    {
        CCom local;
        if (!data)
            data = &local;
        data->SetVal("lState", state);
        ClassCommand(m_setState, data);
        return true;
    }
    return false;
}

int ZItem::ClassCommand(unsigned short command, void* data)
{
    if (m_template)
    {
        if (command == m_setState)
        {
            CCom* params = static_cast<CCom*>(data);
            params->SetVal("rItem", (int)g_pSysInterface->m_engine->GeomPtrToRef(this));
            ZItemTemplate* info = ItemTemplateFromRef(m_template);
            if (info && info->ModifyState(params))
            {
                params->GetVal("lState", (int*)&m_state);
                if (m_autoRemoveGeoms)
                {
                    RefRun it;
                    REH2_FOR_EACH_REF_PTR(m_autoRemoveGeoms, it, entry)
                    {
                        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(*entry);
                        if (!geom)
                            m_autoRemoveGeoms->RunDelRef(&it);
                        else if (!info->CheckStateExists(m_state, objectName(geom)) &&
                                 (!(geom->m_classInfo->Type() & GeomType::Camera) || m_state != IS_ACTIVATE))
                        {
                            m_reusableGeoms->RemoveIfExists(*entry);
                            delete geom;
                            m_autoRemoveGeoms->RunDelRef(&it);
                        }
                    }
                }
                info->SetStates(params);
                UpdateActivate();
            }
            return 0;
        }
        if (command == m_availableStates)
        {
            ZItemTemplate* info = ItemTemplateFromRef(m_template);
            if (info)
            {
                REFTAB* states = info->GetAvailableStates();
                static_cast<CCom*>(data)->SetVal("grftAvailableStates", states != 0);
            }
            return 0;
        }
    }
    ZGEOM::ClassCommand(command, data);
    return 0;
}

void ZItem::OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
                      const float* matrix, const float* position, const void* data)
{
    if (m_pBaseGeom->Control() & BaseGeomControl::NotVisible)
        return;
    ZGEOM* main = GetMain();
    if (!main)
        main = this;
    float transform[9], offset[3], origin[3], childMatrix[9];
    tmat(transform, main->m_pBaseGeom->Mat());
    mmmul(transform, matrix);
    vmmul(offset, main->m_pBaseGeom->Pos(), transform);
    vsub(origin, position, offset);
    for (ZBaseGeom* child = m_last; ForNotGroupsCheck(child); child = child->GetPrev())
    {
        if (child->Prim() && !(child->Control() & BaseGeomControl::NotVisible))
        {
            vmmul(offset, child->Pos(), transform);
            vadd(offset, origin);
            mmmul(childMatrix, child->Mat(), transform);
            unsigned int list = child->ListId();
            child->SetListId(reinterpret_cast<unsigned int>(data));
            child->SetListOwnerDraw(true);
            if (child->m_pExtraGeom->HasOwnerDraw())
                child->m_pExtraGeom->OwnerDraw(owner, id, render, camera, childMatrix, offset, data);
            else
                child->Draw(render, camera, childMatrix, offset, false);
            child->SetListId(list);
        }
    }
}

ZItemTemplateWeapon::ZItemTemplateWeapon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItemTemplate(info, name, base)
{
    vset(m_pos, 0.0f, 0.0f, 0.0f);
    mreset(m_matrix);
    m_unknown_0123 = 0;
    m_unknown_0127 = 0;
    m_canFireProjectiles = false;
    m_canHaveMagazines = true;
    m_timeBetweenShots = 0.5f;
    m_pitchChange = 0;
    m_sniper = false;
    m_ammo = new REFTAB(8, 0);
    m_operations = 0;
    m_weaponType = Pistol;
    m_projectiles = 0;
    m_velocity = 0;
    m_precision = 0;
    m_near = 0;
    m_far = 0;
    m_damage = 0;
    m_impact = 0;
    m_weaponParts = new REFTAB(2, 0);
    m_muzzle = 0;
    m_soundPull = 0;
    m_soundHolster = 0;
    m_soundShot = 0;
    m_soundEmpty = 0;
    m_soundChamber = 0;
    m_soundClipIn = 0;
    m_soundClipOut = 0;
    m_soundOpen = 0;
    m_soundClose = 0;
    m_soundLoad = 0;
    m_soundHammer = 0;
    m_soundChamberClick = 0;
    m_setQuality = REH2_REGISTER_MESSAGE("SniperMainCamera_SetQuality", 1531);
    m_setOrgMatrix = REH2_REGISTER_MESSAGE("SniperMainCamera_SetOrgMatrix", 1532);
    m_setOrgPosition = REH2_REGISTER_MESSAGE("SniperMainCamera_SetOrgPosition", 1533);
    m_setOverlay = REH2_REGISTER_MESSAGE("SniperMainCamera_SetOverlay", 1534);
}

ZItemTemplateWeapon::~ZItemTemplateWeapon()
{
    if (m_ammo)
        delete m_ammo;
    if (m_weaponParts)
        delete m_weaponParts;
}

void ZItemTemplateWeapon::CopyDataBlock(DBLK* block)
{
    ZItemTemplate::CopyDataBlock(block);
    block->Get(reinterpret_cast<int*>(&m_operations), 1);
    block->Get(&m_weaponType, 1);
    block->Get(m_ammo);
    if (block->GetType() == DataTag::Long)
        block->Get(&m_projectiles, 1);
    block->Get(&m_velocity, 1);
    block->Get(&m_precision, 1);
    block->Get(&m_near, 1);
    block->Get(&m_far, 1);
    block->Get(&m_damage, 1);
    block->Get(&m_impact, 1);
    block->Get(&m_timeBetweenShots, 1);
    block->Get(&m_canFireProjectiles, 1);
    block->Get(&m_canHaveMagazines, 1);
    block->Get(&m_sniper, 1);
    if (block->GetType() == DataTag::GeomRefTab)
        block->Get(m_weaponParts);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_muzzle, 1);
    ReadOptionalSoundRef(block, m_soundSet);
    if (block->GetType() == DataTag::Long)
        block->Get(&m_pitchChange, 1);
    block->NextBlock();

    m_timeBetweenShots = 60.0f / m_timeBetweenShots;
    m_velocity *= 100.0f;
    m_near *= 100.0f;
    m_far *= 100.0f;
    if (g_pSysInterface->m_sound && m_soundSet)
    {
        m_soundPull = FindSoundSetMember(m_soundSet, "*_Pull");
        m_soundHolster = FindSoundSetMember(m_soundSet, "*_Holster");
        m_soundShot = FindSoundSetMember(m_soundSet, "*_Shot");
        m_soundEmpty = FindSoundSetMember(m_soundSet, "*_Empty");
        m_soundChamber = FindSoundSetMember(m_soundSet, "*_Chamber");
        m_soundClipIn = FindSoundSetMember(m_soundSet, "*_ClipIn");
        m_soundClipOut = FindSoundSetMember(m_soundSet, "*_ClipOut");
        m_soundOpen = FindSoundSetMember(m_soundSet, "*_Open");
        m_soundClose = FindSoundSetMember(m_soundSet, "*_Close");
        m_soundLoad = FindSoundSetMember(m_soundSet, "*_Load");
        m_soundHammer = FindSoundSetMember(m_soundSet, "*_HammerBack");
        m_soundChamberClick = FindSoundSetMember(m_soundSet, "*_ChamberClick");
    }
}

void ZItemTemplateWeapon::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    if (source->IsDerivedFrom(ZItemTemplateWeapon::TypeID))
    {
        const ZItemTemplateWeapon* weapon = static_cast<const ZItemTemplateWeapon*>(source);
        m_sniper = weapon->m_sniper;
        m_projectiles = weapon->m_projectiles;
        m_timeBetweenShots = weapon->m_timeBetweenShots;
        m_operations = weapon->m_operations;
        m_weaponType = weapon->m_weaponType;
        m_velocity = weapon->m_velocity;
        m_precision = weapon->m_precision;
        m_near = weapon->m_near;
        m_far = weapon->m_far;
        m_damage = weapon->m_damage;
        m_impact = weapon->m_impact;
        m_canHaveMagazines = weapon->m_canHaveMagazines;
        m_canFireProjectiles = weapon->m_canFireProjectiles;
        m_pitchChange = weapon->m_pitchChange;
        if (weapon->m_ammo)
        {
            RefRun it;
            REH2_FOR_EACH_REF(weapon->m_ammo, it, ref)
                m_ammo->Add(ref);
        }
    }
}

bool ZItemTemplateWeapon::Save(ZSaveGame* game)
{
    ZItemTemplate::Save(game);
    *game << m_matrix;
    *game << m_pos;
    *game << m_unknown_0123;
    *game << m_unknown_0127;
    return true;
}

bool ZItemTemplateWeapon::Load(ZLoadGame* game)
{
    ZItemTemplate::Load(game);
    *game >> m_matrix;
    *game >> m_pos;
    *game >> m_unknown_0123;
    *game >> m_unknown_0127;
    return true;
}

void ZItemWeapon::GetFirePosition(float* matrix, float* position)
{
    ZGEOM* exit = GetMuzzleExitPos();
    exit->m_pBaseGeom->GetMatPos(matrix, position);
}

ZGEOM* ZItemWeapon::GetMuzzleExitPos()
{
    return g_pSysInterface->m_engine->GeomRefToPtr(m_muzzleExit);
}

bool ZItemTemplateWeapon::ModifyState(CCom* params)
{
    int state, item, ammoLeft;
    params->GetVal("lState", &state);
    params->GetVal("rItem", &item);
    g_pSysInterface->m_engine->GeomRefToPtr(item);
    params->GetVal("lAmmoLeft", &ammoLeft);
    CCom local;
    return true;
}

void ZItemTemplateWeapon::SetStates(CCom* params)
{
    ZItemTemplate::SetStates(params);
}

bool ZItemTemplateWeapon::HasSniperMode() const
{
    return m_sniper;
}

bool ZItemTemplateWeapon::CanFireProjectiles() const
{
    return m_canFireProjectiles;
}

bool ZItemTemplateWeapon::CanHaveMagazines() const
{
    return m_canHaveMagazines;
}

float ZItemTemplateWeapon::GetTimeBetweenShots() const
{
    return m_timeBetweenShots;
}

int ZItemTemplateWeapon::GetPitchChange() const
{
    return m_pitchChange;
}

// Provisional shared lookup for the template list and selected reference.
static inline ZItemTemplateAmmo* AmmoTemplate(const REF& ref)
{
    return static_cast<ZItemTemplateAmmo*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

ZItemTemplateAmmo* ZItemTemplateWeapon::GetAmmoTemplate(int index) const
{
    return AmmoTemplate(m_ammo->GetRefNr(index));
}

int ZItemTemplateWeapon::GetDefaultProjectilesPerMagazine() const
{
    return m_projectiles;
}

float ZItemTemplateWeapon::GetRecoil() const
{
    const float value = m_precision - 1.0f;
    float result;
    if (value < 0.0f)
        result = 0.0f;
    else if (value > 10.0f)
        result = 10.0f;
    else
        result = value;
    return result * 0.1f;
}

WEAPONOPERATION ZItemTemplateWeapon::SelectNextWeaponOperation(WEAPONOPERATION op) const
{
    if (!GetWeaponOperations())
        return op;
    do
    {
        switch (op)
        {
        case WO_MANUAL: op = WO_SEMIAUTO; break;
        case WO_SEMIAUTO: op = WO_FULLAUTO3; break;
        case WO_FULLAUTO3: op = WO_FULLAUTO; break;
        case WO_FULLAUTO: op = WO_MANUAL; break;
        }
    } while (!((GetWeaponOperations() >> op) & 1));
    return op;
}

int ZItemTemplateWeapon::GetWeaponType() const
{
    return m_weaponType;
}

unsigned int ZItemTemplateWeapon::GetWeaponOperations() const
{
    return m_operations;
}

float ZItemTemplateWeapon::GetMuzzleVelocity() const
{
    return m_velocity;
}

float ZItemTemplateWeapon::GetNearRange() const
{
    return m_near;
}

float ZItemTemplateWeapon::GetFarRange() const
{
    return m_far;
}

static inline ZGEOM* FindMuzzleGeom(const REF& ref, const char* name, const char* child = 0)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom)
        return 0;
    if (!(geom->m_classInfo->Type() & GeomType::Group))
        return 0;
    ZGEOM* part = static_cast<ZGROUP*>(geom)->FindGeom(name, 0);
    if (!child)
        return part;
    if (!part)
        return 0;
    return static_cast<ZGROUP*>(part)->FindGeom(child, 0);
}

ZGEOM* ZItemTemplateWeapon::GetMuzzleFire() const
{
    return FindMuzzleGeom(m_muzzle, "MuzzleFire", "Flame");
}

ZGEOM* ZItemTemplateWeapon::GetMuzzleSmoke() const
{
    return FindMuzzleGeom(m_muzzle, "Smoke");
}

ZGEOM* ZItemTemplateWeapon::GetMuzzleLight() const
{
    return FindMuzzleGeom(m_muzzle, "Omni01");
}

float ZItemTemplateWeapon::CalcDamage(ZItemWeapon* weapon, float distance) const
{
    ZItemTemplateAmmo* ammo = weapon->GetAmmoTemplate();
    if (!ammo)
        return 0.0f;
    if (distance <= m_near)
        return ammo->GetNearDamage() * m_damage;
    if (distance > m_far)
        return ammo->GetFarDamage() * m_damage;
    return (ammo->GetNearDamage() - (ammo->GetNearDamage() - ammo->GetFarDamage()) *
        ((distance - m_near) / (m_far - m_near))) * m_damage;
}

float ZItemTemplateWeapon::CalcImpact(ZItemWeapon*, float distance) const
{
    float scale;
    if (distance <= m_near)
        scale = 1.0f;
    else if (distance > m_far)
        scale = 0.0f;
    else
        scale = 1.0f - (distance - m_near) / (m_far - m_near);
    return scale * m_impact;
}

float ZItemTemplateWeapon::GetPrecisionDegrees() const
{
    return m_precision;
}

ZItemWeapon::ZItemWeapon(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItem(info, name, base)
{
    m_inMagazine = 0;
    m_firing = false;
    m_notReady = false;
    m_reloading = false;
    m_chambering = false;
    m_unknown_00f3 = false;
    m_unknown_00ed = false;
    m_unknown_009a = 0;
    m_rounds = 0;
    vset(m_target, 0.0f, 0.0f, 0.0f);
    m_extraPrecision = 0.0f;
    m_lastShot = TIMETYPE();
    m_halfVolume = false;
    m_blocked = false;
    m_muzzleExit = 0;
    m_cartridgeEject = 0;
    m_muzzleSmoke = 0;
    vset(m_lightPosition, 0.0f, 0.0f, 0.0f);
    m_shotSound = 0;
    m_muzzleFire = 0;
    m_smokeController = 0;
    m_slide = 0;
    m_clip = 0;
    m_activate = REH2_REGISTER_MESSAGE("Activate", 2062);
    m_frameStart = REH2_REGISTER_MESSAGE("FrameStart", 2063);
    m_frameEnd = REH2_REGISTER_MESSAGE("FrameEnd", 2064);
    m_setPosition = REH2_REGISTER_MESSAGE("SetPosition", 2065);
    m_setVelocity = REH2_REGISTER_MESSAGE("SetVelocity", 2066);
    m_parts = new REFTAB(8, 0);
}

ZItemWeapon::~ZItemWeapon()
{
    delete g_pSysInterface->m_engine->GeomRefToPtr(m_muzzleLight);
    delete m_parts;
}

void ZItemWeapon::CopyDataBlock(DBLK* block)
{
    ZItem::CopyDataBlock(block);
    block->Get(&m_inMagazine, 1);
    block->NextBlock();
    if (m_inMagazine == -1 && GetWeaponTemplate())
        m_inMagazine = GetProjectilesPerMagazine();
}

void ZItemWeapon::CopyData(const ZGEOM* source)
{
    ZItem::CopyData(source);
    if (source->IsDerivedFrom(ZItemWeapon::TypeID))
        m_ammo = static_cast<const ZItemWeapon*>(source)->m_ammo;
}

bool ZItemWeapon::Save(ZSaveGame* game)
{
    ZItem::Save(game);
    *game << m_target;
    *game << m_ammo;
    *game << m_inMagazine;
    *game << m_unknown_009a << m_rounds;
    unsigned int operation = m_operation;
    *game << m_lastShot << operation << m_halfVolume;
    *game << m_muzzleExit << m_cartridgeEject << m_muzzleSmoke;
    *game << m_shotSound;
    *game << m_extraPrecision;
    *game << m_muzzleFire << m_smokeController << m_smokeIndex << m_muzzleLight;
    *game << m_lightPosition;
    *game << m_slide << m_clip;
    *game << m_unknown_00ed << m_chamber;
    *game << m_reloading << m_chambering << m_firing << m_notReady << m_unknown_00f3;
    *game << *m_parts;
    *game << m_state;
    *game << m_blocked;
    return true;
}

bool ZItemWeapon::Load(ZLoadGame* game)
{
    ZItem::Load(game);
    *game >> m_target;
    *game >> m_ammo;
    *game >> m_inMagazine;
    *game >> m_unknown_009a >> m_rounds;
    unsigned int operation;
    *game >> m_lastShot >> operation >> m_halfVolume;
    m_operation = (WEAPONOPERATION)operation;
    *game >> m_muzzleExit >> m_cartridgeEject >> m_muzzleSmoke;
    *game >> m_shotSound;
    *game >> m_extraPrecision;
    *game >> m_muzzleFire >> m_smokeController >> m_smokeIndex >> m_muzzleLight;
    *game >> m_lightPosition;
    *game >> m_slide >> m_clip;
    *game >> m_unknown_00ed >> m_chamber;
    *game >> m_reloading >> m_chambering >> m_firing >> m_notReady >> m_unknown_00f3;
    *game >> *m_parts;
    *game >> (unsigned int&)m_state;
    *game >> m_blocked;
    return true;
}

#include "engine/geomsbase/zlight.h"

// Inferred wrapper for the active parts, slide and clip.
static inline REF CopyWeaponPart(ZItemWeapon* weapon, ZGEOM* part)
{
    ZGEOM* copy = weapon->CopyGeom(part, part, weapon, true);
    return g_pSysInterface->m_engine->GeomPtrToRef(copy);
}

void ZItemWeapon::ClassInit2()
{
    InitPickup();
    if (!m_template)
        return;
    SetAmmoTemplate(GetWeaponTemplate()->GetAmmoTemplate(0));
    m_operation = GetWeaponTemplate()->SelectNextWeaponOperation(WO_MANUAL);
    m_chamber = false;
    REFTAB* parts = GetWeaponTemplate()->GetWeaponParts();
    if (parts)
    {
        RefRun it;
        REH2_FOR_EACH_REF(parts, it, ref)
        {
            ZGEOM* part = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (part)
                m_parts->Add(CopyWeaponPart(this, part));
        }
    }
    ZGEOM* hand = GetWeaponTemplate()->FindGeom("PosBox_Hand", 0);
    if (hand)
        SetMain(g_pSysInterface->m_engine->GeomPtrToRef(hand));
    else
        SetMain(g_pSysInterface->m_engine->GeomPtrToRef(this));
    if (GetWeaponTemplate()->CanFireProjectiles())
    {
        ZGEOM* pos = GetWeaponTemplate()->FindGeom("PosBox_MuzzleExit", 0);
        if (pos)
            m_muzzleExit = g_pSysInterface->m_engine->GeomPtrToRef(pos);
        else
            m_muzzleExit = g_pSysInterface->m_engine->GeomPtrToRef(GetMain());
        if (GetWeaponTemplate()->GetWeaponType() != ZItemTemplateWeapon::Revolver)
        {
            pos = GetWeaponTemplate()->FindGeom("PosBox_CartridgeEject", 0);
            if (pos)
                m_cartridgeEject = g_pSysInterface->m_engine->GeomPtrToRef(pos);
        }
        pos = GetWeaponTemplate()->FindGeom("PosBox_MuzzleFlash", 0);
        if (pos)
        {
            ZGEOM* fire = GetWeaponTemplate()->GetMuzzleFire();
            if (fire)
            {
                ZGEOM* copy = CopyGeom(fire, pos, this, false);
                m_muzzleFire = g_pSysInterface->m_engine->GeomPtrToRef(copy);
            }
        }
        pos = GetWeaponTemplate()->FindGeom("PosBox_MuzzleSmoke", 0);
        if (pos)
        {
            m_muzzleSmoke = g_pSysInterface->m_engine->GeomPtrToRef(pos);
            ZGEOM* smoke = GetWeaponTemplate()->GetMuzzleSmoke();
            if (smoke && smoke->IsDerivedFrom(ZParticleTemplate::TypeID))
                static_cast<ZParticleTemplate*>(smoke)->GetController(&m_smokeController, &m_smokeIndex);
        }
        pos = GetWeaponTemplate()->FindGeom("PosBox_Light", 0);
        if (pos)
        {
            ZGEOM* source = GetWeaponTemplate()->GetMuzzleLight();
            if (source)
            {
                ZLIGHT* light = static_cast<ZLIGHT*>(CopyGeom(source, pos, g_pSysInterface->m_engine->m_pRoot, false));
                if (light)
                {
                    vcpy(m_lightPosition, pos->m_pBaseGeom->Pos());
                    light->SetEffectLight(true);
                    light->m_pBaseGeom->MakeDynamic(true);
                    light->m_pBaseGeom->SetAutoRoomAssign(true);
                    m_muzzleLight = g_pSysInterface->m_engine->GeomPtrToRef(light);
                    ZBaseGeom* base = light->m_pBaseGeom;
                    if (!(base->GetType() & GeomType::Group))
                        base->SetControl(BaseGeomControl::RealtimeLight, 0);
                    base->SetControl(BaseGeomControl::LightListDirty, 0);
                }
            }
        }
        if (GetWeaponTemplate()->CanHaveMagazines())
        {
            ZGEOM* slide = GetWeaponTemplate()->FindGeom("Slide", 0);
            if (slide)
                m_slide = CopyWeaponPart(this, slide);
            ZGEOM* clip = GetWeaponTemplate()->FindGeom("Clip", 0);
            if (clip)
                m_clip = CopyWeaponPart(this, clip);
        }
    }
    g_pSysInterface->m_engine->UnlockMinMax();
    CalcCenSize();
    g_pSysInterface->m_engine->LockMinMax();
    SetItemOwner(m_owner, 0, true);
    // VC6 keeps the complemented control byte live through the register restores.
    if (!m_pBaseGeom->Active())
        static_cast<char*>(CalcTotalName(true));
}

static inline void DrawWeaponPart(ZBaseGeom* child, ZRender* render, ZCAMERA* camera,
                                  const float* transform, const float* origin, float* offset, float* childMatrix)
{
    if (child->Prim() && !(child->Control() & BaseGeomControl::NotVisible))
    {
        vmmul(offset, child->Pos(), transform);
        vadd(offset, origin);
        mmmul(childMatrix, child->Mat(), transform);
        child->Draw(render, camera, childMatrix, offset, false);
    }
}

void ZItemWeapon::OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
                            const float* matrix, const float* position, const void* data)
{
    if (render->ShadowMode())
    {
        if (m_pBaseGeom->Control() & BaseGeomControl::NotVisible)
            return;
        ZGEOM* main = GetMain();
        if (!main)
            main = this;
        float transform[9], offset[3];
        RefRun it;
        float origin[3], childMatrix[9];
        tmat(transform, main->m_pBaseGeom->Mat());
        mmmul(transform, matrix);
        vmmul(offset, main->m_pBaseGeom->Pos(), transform);
        vsub(origin, position, offset);
        if (m_parts)
        {
            REH2_FOR_EACH_REF(m_parts, it, ref)
            {
                ZBaseGeom* child = g_pSysInterface->m_engine->GeomRefToPtr(ref)->m_pBaseGeom;
                DrawWeaponPart(child, render, camera, transform, origin, offset, childMatrix);
            }
        }
        ZGEOM* clip = g_pSysInterface->m_engine->GeomRefToPtr(m_clip);
        if (clip)
        {
            ZBaseGeom* child = clip->m_pBaseGeom;
            DrawWeaponPart(child, render, camera, transform, origin, offset, childMatrix);
        }
        ZGEOM* slide = g_pSysInterface->m_engine->GeomRefToPtr(m_slide);
        if (slide)
        {
            ZBaseGeom* child = slide->m_pBaseGeom;
            DrawWeaponPart(child, render, camera, transform, origin, offset, childMatrix);
        }
    }
    else
        ZItem::OwnerDraw(owner, id, render, camera, matrix, position, data);
}

// Both item paths mark the child before dispatching its two init
// events. Unlike InitGeomHierarchy they keep the child pointer.
static inline void InitItemChild(ZBaseGeom* const& child)
{
    child->ClassInit();
    child->SetControl(BaseGeomControl::EventsInitialized, 0);
    child->CallEvents(EventType::Init, 0, 0, 0);
    child->CallEvents(EventType::Init2, 0, 0, 0);
    child->ClassInit2();
}

static inline void RemoveItemState(ZGEOM* geom)
{
    ZEventBase* state = geom->FindEvent("ItemState*");
    if (state)
        state->Delete(geom);
}

ZGEOM* ZItemWeapon::CopyGeom(ZGEOM* source, ZGEOM* transform, ZGROUP* parent, bool active)
{
    ZGEOM* copy = source->DuplicateToResource(parent, GeomResourceId::Item, 0, 0, true);
    if (copy)
    {
        copy->m_pBaseGeom->SetControl(0, BaseGeomControl::EventsInitialized);
        if (active)
            copy->MakeActive();
        RemoveItemState(copy);
        float matrix[9], position[3];
        transform->m_pBaseGeom->GetMatPos(matrix, position);
        copy->SetMatPos(matrix, position);
        ZBaseGeom* original = source->m_pBaseGeom;
        for (ZBaseGeom* child = copy->m_pBaseGeom; child; copy->RecurGetNext((const ZBaseGeom**)&child))
        {
            if (!(child->Control() & BaseGeomControl::EventsInitialized))
            {
                unsigned int prim = child->Prim();
                InitItemChild(child);
                if (child->Prim() != prim)
                    original->SetPrim(child->Prim());
            }
            source->RecurGetNext((const ZBaseGeom**)&original);
        }
        return copy;
    }
    return 0;
}

SREF ZItem::PlaySound(unsigned int id)
{
    SREF result = 0;
    if (id)
    {
        ZGROUP* group;
        if (GetItemOwner())
            group = GetItemOwner()->Parent()->m_pBaseGeom->GetOwnerRoom();
        else
            group = this;
        float matrix[9], position[3];
        GetMainItemRootTM(matrix, position);
        group->GetLocalMatPos(matrix, position);
        result = group->AddSound3d(matrix, position, id, 0,
            g_pSysInterface->m_engine->GeomPtrToRef(GetItemOwner()), 0);
    }
    return result;
}

SREF ZItemWeapon::PlaySound(unsigned int id)
{
    SREF ref = ZItem::PlaySound(id);
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            ZItemTemplateWeapon* info = GetWeaponTemplate();
            sound->SetPitch((int)((g_pSysInterface->FRand(REH2_SOURCE_FILE, 2474) - 0.5) *
                                  info->GetPitchChange()));
            if (m_halfVolume)
                sound->m_level = 0.5f;
        }
    }
    return ref;
}

void ZItemWeapon::PlayHalfVolume(bool half)
{
    if (half)
        m_halfVolume = true;
    else
        m_halfVolume = false;
}

int ZItemWeapon::ClassCommand(unsigned short command, void* data)
{
    return ZItem::ClassCommand(command, data);
}

bool ZItemWeapon::VerifyItemTemplate(const ZItemTemplate* info) const
{
    if (!info)
        return false;
    return IsExactTemplate(info, ZItemTemplateWeapon::TypeID);
}

void ZItemWeapon::SetAmmoTemplate(ZItemTemplateAmmo* ammo)
{
    m_ammo = g_pSysInterface->m_engine->GeomPtrToRef(ammo);
}

ZItemTemplateAmmo* ZItemWeapon::GetAmmoTemplate() const
{
    return AmmoTemplate(m_ammo);
}

int ZItemWeapon::GetProjectilesInMagazine() const
{
    return m_inMagazine;
}

int ZItemWeapon::GetProjectilesPerMagazine() const
{
    int count = GetWeaponTemplate()->GetDefaultProjectilesPerMagazine();
    if (count)
        return count;
    if (!GetAmmoTemplate())
        return -1;
    return GetAmmoTemplate()->GetDefaultProjectilesPerMagazine();
}

void ZItemWeapon::SetProjectilesInMagazine(int count)
{
    m_inMagazine = count;
}

void ZItemWeapon::SetBulletInChamber(bool enabled)
{
    if (GetProjectilesInMagazine())
        m_chamber = enabled;
}

void ZItemWeapon::SetTarget(const float* position)
{
    vcpy(m_target, position);
}

WEAPONOPERATION ZItemWeapon::GetWeaponOperation() const
{
    return m_operation;
}

void ZItemWeapon::SetWeaponOperation(WEAPONOPERATION operation)
{
    m_operation = operation;
}

void ZItemWeapon::SelectNextWeaponOperation()
{
    m_operation = GetWeaponTemplate()->SelectNextWeaponOperation(m_operation);
}

void ZItemWeapon::ReloadStart()
{
    ZItem::SetState(IS_EXTRA1, 0);
    ZGEOM* slide = g_pSysInterface->m_engine->GeomRefToPtr(m_slide);
    if (slide)
    {
        slide->SendCommand(m_frameStart, (void*)4, 0);
        slide->SendCommand(m_frameEnd, (void*)-1, 0);
        slide->SendCommand(m_activate, this, 0);
    }
    ZGEOM* owner = GetItemOwner();
    if (owner && owner->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID) && static_cast<ZCTRLIKLNKOBJ*>(owner)->GetController())
        return;
    ZGEOM* clip = g_pSysInterface->m_engine->GeomRefToPtr(m_clip);
    if (clip)
    {
        if (!clip->m_pBaseGeom->Active())
            clip->MakeActive();
        clip->SendCommand(m_frameStart, (void*)4, 0);
        clip->SendCommand(m_frameEnd, (void*)-1, 0);
        clip->SendCommand(m_activate, this, 0);
    }
}

void ZItemWeapon::ReloadEnd()
{
    SetBulletInChamber(true);
}

void ZItemWeapon::ChamberStart()
{
    if (GetProjectilesInMagazine())
        ZItem::SetState(IS_EXTRA2, 0);
}

void ZItemWeapon::ChamberEnd()
{
    if (GetProjectilesInMagazine())
    {
        ZItem::SetState(IS_NORMAL, 0);
        m_chamber = true;
    }
}

void ZItemWeapon::FireStart()
{
    if (!GetAmmoTemplate())
        return;
    switch (m_operation)
    {
    case WO_MANUAL:
    case WO_SEMIAUTO:
        m_rounds = 1;
        break;
    case WO_FULLAUTO3:
        m_rounds = 3;
        break;
    case WO_FULLAUTO:
        m_rounds = m_inMagazine;
        break;
    }
    m_rounds = m_rounds < m_inMagazine ? m_rounds : m_inMagazine;
    if (m_rounds && m_chamber)
    {
        EnableClassCall(EventType::FrameUpdate, 0);
        ClassFrameUpdate();
    }
    else if (!m_rounds)
    {
        // Empty magazine and empty chamber dispatch separately on both targets.
        PlaySound(GetWeaponTemplate()->GetSoundEmpty());
    }
    else
    {
        PlaySound(GetWeaponTemplate()->GetSoundEmpty());
    }
}

void ZItemWeapon::FireEnd()
{
    DisableClassCall(EventType::FrameUpdate);
    m_rounds = 0;
}

void ZItemWeapon::FireRound()
{
    ZItemTemplateAmmo* ammo = GetAmmoTemplate();
    float rootMatrix[9], rootPosition[3], matrix[9];
    GetItemRootTM(rootMatrix, rootPosition);
    if (m_muzzleExit)
    {
        int count = ammo->GetProjectilesPerShot();
        for (int i = 0; i < count; ++i)
        {
            ZGEOM* projectile = ammo->GetProjectileInstance();
            if (projectile)
            {
                ZGEOM* exit = g_pSysInterface->m_engine->GeomRefToPtr(m_muzzleExit);
                float position[3];
                exit->m_pBaseGeom->GetMatPos(matrix, position);
                mmmul(matrix, rootMatrix);
                vmmul(position, rootMatrix);
                vadd(position, rootPosition);
                projectile->SetMatPos(matrix, position);
                projectile->SendCommand(m_activate, this, 0);
            }
        }
    }
    {
        float target[3];
        GetTarget(target);
    }
    if (m_cartridgeEject)
    {
        ZGEOM* cartridge = ammo->GetCartridgeInstance();
        if (cartridge)
        {
            GetItemOwner()->m_pBaseGeom->GetOwnerRoom()->AttachGeom(cartridge, false, true);
            ZGEOM* eject = g_pSysInterface->m_engine->GeomRefToPtr(m_cartridgeEject);
            float ejectMatrix[9], ejectPosition[3];
            eject->m_pBaseGeom->GetMatPos(ejectMatrix, ejectPosition);
            const float angle = 10.0f * 3.14159265f / 180.0f;
            float angles[3];
            angles[0] = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 2775) - 0.5) * angle;
            angles[1] = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 2775) - 0.5) * angle;
            angles[2] = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 2775) - 0.5) * angle;
            mrot(ejectMatrix, angles);
            mmmul(ejectMatrix, rootMatrix);
            vmmul(ejectPosition, rootMatrix);
            vadd(ejectPosition, rootPosition);
            cartridge->SetRootTM(ejectMatrix, ejectPosition);
            SRigidBodyVelocity velocity;
            mcpy(velocity.matrix, ejectMatrix);
            mcpy(velocity.nextMatrix, ejectMatrix);
            vcpy(velocity.position, ejectPosition);
            vaddscalar(velocity.nextPosition, velocity.position, ejectMatrix + 3, 10.0f);
            float axis[3];
            vrand(axis);
            vnorm(axis);
            mrotaxis(5.0f, axis[0], axis[1], axis[2], matrix);
            mmmul(velocity.nextMatrix, matrix);
            velocity.interval = 0.018f;
            cartridge->SendCommand(m_activate, (void*)1, 0);
            cartridge->SendCommand(m_setPosition, ejectPosition, 0);
            cartridge->SendCommand(m_setVelocity, &velocity, 0);
        }
    }
    if (m_muzzleSmoke)
    {
        ZParticleController* smoke = ParticleController(m_smokeController);
        if (smoke)
        {
            ZGEOM* pos = g_pSysInterface->m_engine->GeomRefToPtr(m_muzzleSmoke);
            float position[3];
            pos->m_pBaseGeom->GetMatPos(matrix, position);
            mmmul(matrix, rootMatrix);
            vmmul(position, rootMatrix);
            vadd(position, rootPosition);
            float offset[3], velocity[3];
            offset[0] = 0.0f;
            offset[1] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 2817) * 30.0f - 15.0f;
            offset[2] = g_pSysInterface->FRand(REH2_SOURCE_FILE, 2817) * 30.0f - 15.0f;
            vadd(position, offset);
            vset(velocity, 0.0f, 0.0f, 0.0f);
            smoke->CreateParticle(m_smokeIndex, position, velocity,
                g_pSysInterface->m_frameTime, g_pSysInterface->m_frameTime);
        }
    }
    ZGEOM* fire = g_pSysInterface->m_engine->GeomRefToPtr(m_muzzleFire);
    if (fire)
    {
        if (!fire->m_pBaseGeom->Active())
            fire->MakeActive();
        fire->SendCommand(m_activate, this, 0);
    }
    ZGEOM* light = g_pSysInterface->m_engine->GeomRefToPtr(m_muzzleLight);
    if (light)
    {
        float position[3];
        vmmul(position, m_lightPosition, rootMatrix);
        vadd(position, rootPosition);
        light->SetRootTM(rootMatrix, position);
        if (!light->m_pBaseGeom->Active())
            light->MakeActive();
        light->SendCommand(m_activate, this, 0);
    }
    ZGEOM* slide = g_pSysInterface->m_engine->GeomRefToPtr(m_slide);
    if (slide)
    {
        slide->SendCommand(m_frameStart, 0, 0);
        if (m_inMagazine == 1)
            slide->SendCommand(m_frameEnd, (void*)1, 0);
        else
            slide->SendCommand(m_frameEnd, (void*)3, 0);
        slide->SendCommand(m_activate, this, 0);
    }
    if (m_shotSound)
    {
        DeleteSoundObject(m_shotSound);
        m_shotSound = 0;
    }
    if (GetWeaponTemplate()->GetSoundShot())
    {
        if (GetItemOwner())
            GetItemOwner()->Parent()->m_pBaseGeom->GetOwnerRoom();
        m_shotSound = PlaySound(GetWeaponTemplate()->GetSoundShot());
    }
}

void ZItemWeapon::ClassFrameUpdate()
{
    if (!m_blocked && m_rounds && m_chamber &&
        (m_lastShot + GetWeaponTemplate()->GetTimeBetweenShots()).secs <= g_pSysInterface->m_frameTime.secs)
    {
        if (m_rounds)
        {
            ScopeFire();
            FireRound();
            --m_inMagazine;
            --m_rounds;
            if (m_operation == WO_MANUAL)
                m_chamber = false;
            m_lastShot = g_pSysInterface->m_frameTime;
            ZGEOM* owner = GetItemOwner();
            if (owner && owner->IsDerivedFrom(ZPlayer::TypeID))
                static_cast<ZPlayer*>(owner)->WeaponShotFired();
        }
        else if (!m_inMagazine)
            m_chamber = false;
    }
}

bool ZItemWeapon::GetTarget(float* position) const
{
    vcpy(position, m_target);
    int zero = position[0] == 0.0f && position[1] == 0.0f && position[2] == 0.0f;
    return !(unsigned char)zero;
}

void ZItemWeapon::ScopeFire()
{
    if (!GetWeaponTemplate()->HasSniperMode())
        return;
    if (!GetItemOwner())
        return;
    if (GetItemOwner()->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID) &&
        static_cast<ZCTRLIKLNKOBJ*>(GetItemOwner())->GetController() == ZCTRLIKLNKOBJ::Controller1)
        return;
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("ScopeCamera", &ref);
    bool fire = true;
    SendCommand((unsigned int)ref, REH2_REGISTER_MESSAGE("coolioFIRE", 2939), &fire);
}

bool ZItemWeapon::ScopeReady()
{
    if (!GetWeaponTemplate()->HasSniperMode())
        return true;
    if (!GetItemOwner())
        return true;
    if (GetItemOwner()->IsDerivedFrom(ZCTRLIKLNKOBJ::TypeID) &&
        static_cast<ZCTRLIKLNKOBJ*>(GetItemOwner())->GetController() == ZCTRLIKLNKOBJ::Controller1)
        return true;
    CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
    int ref = 0;
    scene->GetVal("ScopeCamera", &ref);
    bool ready = true;
    SendCommand((unsigned int)ref, REH2_REGISTER_MESSAGE("coolioSTART", 2963), &ready);
    return GetBulletInChamber() ? ready : false;
}

static inline void DeactivateMuzzleEffect(const REF& ref)
{
    ZGEOM* effect = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (effect)
        effect->MakeInactive();
}

bool ZItemWeapon::SetState(ITEMSTATE state, CCom* data)
{
    if (UnhideAndCheckState(this, state))
        return true;
    switch (state)
    {
    case IS_ACTIVATE:
        if (ScopeReady())
        {
            if (!m_firing && !m_notReady)
            {
                m_firing = true;
                FireStart();
            }
        }
        else if (!GetWeaponTemplate()->HasSniperMode())
            m_notReady = true;
        break;
    case IS_EXTRA1:
        if (!m_reloading)
        {
            m_reloading = true;
            ReloadStart();
        }
        break;
    case IS_EXTRA2:
        if (!m_chambering)
        {
            m_chambering = true;
            ChamberStart();
        }
        break;
    case IS_NORMAL:
        SetFireBlocked(false);
        if (m_notReady)
            m_notReady = false;
        else if (m_firing)
        {
            m_firing = false;
            FireEnd();
        }
        if (m_reloading)
        {
            m_reloading = false;
            ReloadEnd();
        }
        if (m_chambering)
        {
            m_chambering = false;
            ChamberEnd();
        }
        break;
    case IS_HIDE:
    case IS_SHOW:
        break;
    default:
        ModuleDebugBreak();
        return ZItem::SetState(state, data);
    }
    if (UpdateItemActivity(this, state))
    {
        DeactivateMuzzleEffect(m_muzzleLight);
        DeactivateMuzzleEffect(m_muzzleFire);
    }
    m_state = state;
    return true;
}

ZItemButton::ZItemButton(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItem(info, name, base), m_target(0), m_message(0)
{
}

ZItemButton::~ZItemButton()
{
}

void ZItemButton::CopyDataBlock(DBLK* block)
{
    ZItem::CopyDataBlock(block);
    block->Get(&m_target, 1);
    block->Get(&m_message, 1);
    block->NextBlock();
}

int ZItemButton::ClassCommand(unsigned short command, void* data)
{
    if (m_template)
    {
        if (command == m_setState)
        {
            int state;
            static_cast<CCom*>(data)->GetVal("lState", &state);
            if (state == IS_ACTIVATE && m_target)
                SendCommand(m_target, m_message, (void*)ConvPtr(this));
        }
        else if (command == m_message)
        {
            SetState(IS_NORMAL, 0);
            return 0;
        }
    }
    ZItem::ClassCommand(command, data);
    return 0;
}

ZItemAmmo::ZItemAmmo(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItem(info, name, base)
{
    m_nrProjectiles = 0;
}

ZItemAmmo::~ZItemAmmo()
{
}

void ZItemAmmo::CopyDataBlock(DBLK* block)
{
    ZItem::CopyDataBlock(block);
    block->Get(&m_nrProjectiles, 1);
    block->NextBlock();
}

void ZItemAmmo::CopyData(const ZGEOM* source)
{
    ZItem::CopyData(source);
    if (source->IsDerivedFrom(ZItemAmmo::TypeID))
        m_nrProjectiles = static_cast<const ZItemAmmo*>(source)->m_nrProjectiles;
}

bool ZItemAmmo::Save(ZSaveGame* game)
{
    if (!ZItem::Save(game))
        return false;
    *game << m_nrProjectiles;
    return true;
}

bool ZItemAmmo::Load(ZLoadGame* game)
{
    if (!ZItem::Load(game))
        return false;
    *game >> m_nrProjectiles;
    return true;
}

bool ZItemAmmo::VerifyItemTemplate(const ZItemTemplate* info) const
{
    if (!info)
        return false;
    return IsExactTemplate(info, ZItemTemplateAmmo::TypeID);
}

int ZItemAmmo::GetNrProjectiles() const
{
    return m_nrProjectiles;
}

void ZItemAmmo::SetNrProjectiles(int count)
{
    m_nrProjectiles = count;
}

void ZItemAmmo::AddNrProjectiles(int count)
{
    m_nrProjectiles += count;
}

void ZItemAmmo::SubNrProjectiles(int count)
{
    m_nrProjectiles -= count;
}

void ZItemAmmo::EnableItemFrameUpdate()
{
}

void ZItemAmmo::DisableItemFrameUpdate()
{
}

inline void ZItemTemplateAmmo::Instances::Duplicate(ZGEOM* geom)
{
    ZGEOM* copy = geom->DuplicateInit(g_pSysInterface->m_engine->m_pRoot, 0, 0, 0, 0, 0, true);
    refs[next] = g_pSysInterface->m_engine->GeomPtrToRef(copy);
}

ZItemTemplateAmmo::ZItemTemplateAmmo(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItemTemplate(info, name, base)
{
    m_nearDamage = 0.0f;
    m_farDamage = 0.0f;
    m_ammoType = AmmoNone;
    m_projectile = 0;
    m_cartridge = 0;
    m_projectilesPerShot = 1;
    m_projectiles.next = 0;
    m_projectiles.count = 20;
    m_projectiles.refs = new REF[m_projectiles.count];
    memset(m_projectiles.refs, 0, m_projectiles.count * sizeof(REF));
    m_cartridges.next = 0;
    m_cartridges.count = 5;
    m_cartridges.refs = new REF[m_cartridges.count];
    memset(m_cartridges.refs, 0, m_cartridges.count * sizeof(REF));
}

ZItemTemplateAmmo::~ZItemTemplateAmmo()
{
    delete[] m_cartridges.refs;
    delete[] m_projectiles.refs;
}

void ZItemTemplateAmmo::SetStates(CCom* params)
{
    ZItemTemplate::SetStates(params);
}

void ZItemTemplateAmmo::CopyDataBlock(DBLK* block)
{
    ZItemTemplate::CopyDataBlock(block);
    block->Get(&m_defaultProjectiles, 1);
    block->Get(&m_nearDamage, 1);
    block->Get(&m_farDamage, 1);
    int ammoType;
    block->Get(&ammoType, 1);
    m_ammoType = static_cast<AMMOTYPE>(ammoType);
    block->Get(&m_projectile, 1);
    block->Get(&m_cartridge, 1);
    if (block->GetType() == DataTag::Long)
        block->Get(&m_projectilesPerShot, 1);
    else
        m_projectilesPerShot = 1;
    block->NextBlock();
}

void ZItemTemplateAmmo::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    if (source->IsDerivedFrom(ZItemTemplateAmmo::TypeID))
    {
        const ZItemTemplateAmmo* ammo = static_cast<const ZItemTemplateAmmo*>(source);
        m_defaultProjectiles = ammo->m_defaultProjectiles;
        m_projectilesPerShot = ammo->m_projectilesPerShot;
        m_nearDamage = ammo->m_nearDamage;
        m_farDamage = ammo->m_farDamage;
        m_ammoType = ammo->m_ammoType;
        m_projectile = ammo->m_projectile;
        m_cartridge = ammo->m_cartridge;
    }
}

float ZItemTemplateAmmo::GetNearDamage() const
{
    return m_nearDamage;
}

float ZItemTemplateAmmo::GetFarDamage() const
{
    return m_farDamage;
}

int ZItemTemplateAmmo::GetDefaultProjectilesPerMagazine() const
{
    return m_defaultProjectiles;
}

unsigned int ZItemTemplateAmmo::GetAmmoType() const
{
    return m_ammoType;
}

bool ZItemTemplateAmmo::IsHeavyCaliber() const
{
    return m_ammoType >= Ammo762;
}

inline ZGEOM* ZItemTemplateAmmo::Instances::Next()
{
    REF ref = refs[next];
    if (++next == count)
        next = 0;
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom->m_pBaseGeom->Active())
        geom->MakeActive();
    return geom;
}

ZGEOM* ZItemTemplateAmmo::GetProjectile() const
{
    return g_pSysInterface->m_engine->GeomRefToPtr(m_projectile);
}

ZGEOM* ZItemTemplateAmmo::GetProjectileInstance()
{
    if (m_projectiles.NeedsCopy())
    {
        ZGEOM* projectile = GetProjectile();
        if (!projectile)
            return 0;
        m_projectiles.Duplicate(projectile);
    }
    return m_projectiles.Next();
}

ZGEOM* ZItemTemplateAmmo::GetCartridge() const
{
    return g_pSysInterface->m_engine->GeomRefToPtr(m_cartridge);
}

ZGEOM* ZItemTemplateAmmo::GetCartridgeInstance()
{
    if (m_cartridges.NeedsCopy())
    {
        ZGEOM* cartridge = GetCartridge();
        if (!cartridge)
            return 0;
        m_cartridges.Duplicate(cartridge);
    }
    return m_cartridges.Next();
}

bool ZItemTemplateAmmo::Save(ZSaveGame* game)
{
    ZItemTemplate::Save(game);
    *game << m_projectiles.next;
    game->Add(m_projectiles.refs, m_projectiles.count * sizeof(unsigned int));
    *game << m_cartridges.next;
    game->Add(m_cartridges.refs, m_cartridges.count * sizeof(unsigned int));
    return true;
}

bool ZItemTemplateAmmo::Load(ZLoadGame* game)
{
    ZItemTemplate::Load(game);
    *game >> m_projectiles.next;
    game->Get(m_projectiles.refs, m_projectiles.count * sizeof(unsigned int));
    *game >> m_cartridges.next;
    game->Get(m_cartridges.refs, m_cartridges.count * sizeof(unsigned int));
    return true;
}

ZItemTemplateContainer::ZItemTemplateContainer(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItemTemplate(info, name, base)
{
    m_validItems = new REFTAB(8, 0);
}

ZItemTemplateContainer::~ZItemTemplateContainer()
{
    delete m_validItems;
}

void ZItemTemplateContainer::CopyDataBlock(DBLK* block)
{
    ZItemTemplate::CopyDataBlock(block);
    block->Get(m_validItems);
    block->NextBlock();
}

void ZItemTemplateContainer::CopyData(const ZGEOM* source)
{
    ZItemTemplate::CopyData(source);
    if (source->IsDerivedFrom(ZItemTemplateContainer::TypeID))
    {
        const ZItemTemplateContainer* other = static_cast<const ZItemTemplateContainer*>(source);
        if (other->m_validItems)
        {
            RefRun it;
            REH2_FOR_EACH_REF(other->m_validItems, it, ref)
                m_validItems->Add(ref);
        }
    }
}

bool ZItemTemplateContainer::CanContainItem(const ZItem* item) const
{
    REF type = g_pSysInterface->m_engine->GeomPtrToRef(item->GetItemTemplate());
    if (m_validItems)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_validItems, it, ref)
            if (ref == type)
                return true;
    }
    return false;
}

ZItemContainer::ZItemContainer(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZItem(info, name, base), m_placeActions(false)
{
    m_containedItems = new REFTAB(8, 0);
    m_removeItem = REH2_REGISTER_MESSAGE("MSG_REMOVEITEMFROMINVENTORY", 3471);
}

ZItemContainer::~ZItemContainer()
{
    delete m_containedItems;
}

void ZItemContainer::CopyDataBlock(DBLK* block)
{
    ZItem::CopyDataBlock(block);
    block->Get(m_containedItems);
    block->NextBlock();
}

void ZItemContainer::CopyData(const ZGEOM* source)
{
    ZItem::CopyData(source);
    source->IsDerivedFrom(ZItemContainer::TypeID);
}

void ZItemContainer::ClassInit2()
{
    ZItem::ClassInit2();
    REFTAB* items = m_containedItems;
    m_containedItems = new REFTAB(32, 0);
    if (items)
    {
        RefRun it;
        REH2_FOR_EACH_REF(items, it, ref)
        {
            ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!item)
                continue;
            if (item->IsDerivedFrom(ZItemTemplate::TypeID))
                item = static_cast<ZItemTemplate*>(item)->CreateItem(g_pSysInterface->m_engine->m_pRoot);
            else if (!item->IsDerivedFrom(ZItem::TypeID))
            {
                (char*)item->CalcTotalName(true), (char*)CalcTotalName(true);
                continue;
            }
            InsertItem(g_pSysInterface->m_engine->GeomPtrToRef(item));
        }
    }
    EnableClassCall(EventType::FrameUpdate, 0);
}

inline void ZItemContainer::EnableContainedPickup(bool enable)
{
    if (m_containedItems)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_containedItems, it, item)
            REH2_RESOLVE_ITEM(item)->EnablePickup(enable);
    }
}

REF ZItemContainer::SetItemOwner(REF ref, ZGROUP* parent, bool notify)
{
    if (!ref)
    {
        if (!m_placeActions)
        {
            m_placeActions = true;
            REFTAB* valid = static_cast<ZItemTemplateContainer*>(GetItemTemplate())->GetValidItems();
            if (valid)
            {
                RefRun it;
                REH2_FOR_EACH_REF(valid, it, type)
                {
                    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(type);
                    CAction* action = GetAction(ACTION_TYPE_PLACE_SLOT);
                    char label[48];
                    const char* format = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                        "AllLevels/Actions", "PlaceX");
                    const char* name = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                        "AllLevels/Items/ShortNames", objectName(item));
                    g_pSysInterface->BeforeFormat()->SPrintF(label, format, name);
                    if (action)
                    {
                        action->Initialize(label, label, ACTION_TYPE_PLACE_ITEM, 0, 0, PlacePriority, 0, type);
                        action->Show();
                    }
                }
            }
        }
        EnableContainedPickup(true);
    }
    else
    {
        m_placeActions = false;
        CAction* action;
        while ((action = GetAction(ACTION_TYPE_PLACE_ITEM)) != 0)
        {
            action->Initialize("", "", ACTION_TYPE_PLACE_SLOT, 0, 0, PlacePriority, 0, 0);
            action->Hide();
        }
        EnableContainedPickup(false);
    }
    return ZItem::SetItemOwner(ref, parent, notify);
}

int ZItemContainer::ClassCommand(unsigned short command, void* data)
{
    if (command == m_removeItem)
        RemoveItem((unsigned int)data);
    return ZItem::ClassCommand(command, data);
}

void ZItemContainer::ClassFrameUpdate()
{
}

bool ZItemContainer::Save(ZSaveGame* game)
{
    ZItem::Save(game);
    *game << *m_containedItems;
    *game << m_placeActions;
    return true;
}

bool ZItemContainer::Load(ZLoadGame* game)
{
    ZItem::Load(game);
    *game >> *m_containedItems;
    *game >> m_placeActions;
    return true;
}

void ZItemContainer::OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
    const float* matrix, const float* position, const void* data)
{
    ZItem::OwnerDraw(owner, id, render, camera, matrix, position, data);
}

bool ZItemContainer::VerifyItemTemplate(const ZItemTemplate* info) const
{
    if (!info)
        return false;
    return IsExactTemplate(info, ZItemTemplateContainer::TypeID);
}

void ZItemContainer::InsertItem(REF ref)
{
    ZItem* item = REH2_RESOLVE_ITEM(ref);
    if (!static_cast<ZItemTemplateContainer*>(GetItemTemplate())->CanContainItem(item))
    {
        (char*)item->CalcTotalName(true), (char*)CalcTotalName(true);
        return;
    }
    item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(this), this, true);
    item->EnablePickup(true);
    item->m_pBaseGeom->MakeDynamic(false);
    ZGEOM* place = GetItemTemplate()->FindGeom("PosBox_PlaceItem", 0);
    float matrix[9], position[3];
    if (place)
        place->m_pBaseGeom->GetMatPos(matrix, position);
    else
    {
        mreset(matrix);
        position[0] = position[1] = position[2] = 0.0f;
    }
    item->Place(matrix, position);
    m_containedItems->Add(ref);
}

void ZItemContainer::RemoveItem(REF ref)
{
    m_containedItems->Remove(ref);
}

REFTAB* ZItemContainer::GetContainedItems() const
{
    return m_containedItems;
}

inline bool ZItemState::IsMain()
{
    return m_isMain;
}

inline unsigned int ZItemState::GetSound() const
{
    return m_sound;
}

ZItemState::ZItemState()
{
    m_setState = REH2_REGISTER_MESSAGE("MSG_ITEMSETSTATE", 3731);
    m_getAnimName = REH2_REGISTER_MESSAGE("MSG_ITEMGETANIMNAME", 3732);
    m_create = REH2_REGISTER_MESSAGE("MSG_ITEMSTATECREATE", 3733);
    m_soundObject = 0;
}

void ZItemState::ReadInput(DBREAD& input)
{
    m_stateMask = input;
    m_isMain = (int)input != 0;
    m_destination = static_cast<Destination>(static_cast<int>(input));
    m_activateDelay = input;
    m_deactivateTime = input;
    m_reuseStateGeom = (int)input != 0;
    m_autoRemove = (int)input != 0;
    m_animName = (char*)input;
    m_useGeom = input;
    m_sound = input;
    m_keepSoundInItem = (int)input != 0;
    m_onlyVisible = (int)input != 0;
}

void ZItemState::Init(ZGEOM*, DBREAD& input)
{
    if (m_geom->m_pBaseGeom->Active())
    {
        Remove();
        return;
    }
    ReadInput(input);
    if (m_geom->Parent()->IsDerivedFrom(ZItemTemplate::TypeID))
        static_cast<ZItemTemplate*>(m_geom->Parent())->StateNotify(m_geom, m_stateMask);
    else
        Remove();
}

bool ZItemState::Save(ZSaveGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    return true;
}

bool ZItemState::Load(ZLoadGame*)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    ReadInput(*GetInput());
    return true;
}

int ZItemState::Command(unsigned short command, void* data)
{
    if (command == m_setState)
        SetItemGeometry(static_cast<ZItemTemplate*>(m_geom->Parent()), static_cast<ZItem*>(data));
    else if (command == m_getAnimName)
    {
        CCom* params = static_cast<CCom*>(data);
        int ref;
        params->GetVal("rItem", &ref);
        ZItem* item = REH2_RESOLVE_ITEM(ref);
        GetItemSettings(params);
        item->AddActivate(this, g_pSysInterface->m_frameTime + m_activateDelay);
    }
    return 0;
}

void ZItemState::End()
{
}

void ZItemState::GetItemSettings(CCom* params)
{
    if (m_animName.Length())
        params->SetVal("strAnimName", (char*)m_animName);
}

ZGEOM* ZItemState::GetUseGeom(ZItem*)
{
    if (m_useGeom)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_useGeom);
        if (geom)
            return geom;
    }
    return 0;
}

void ZItemState::EnableCamera(ZCAMERA* camera)
{
    if (striwcmp(objectName(camera), "*Overlay"))
    {
        CCom* scene = g_pSysInterface->m_engine->GetSceneCom();
        int ref = 0;
        scene->GetVal("rActiveCameraList", &ref);
        if (ref)
        {
            ZGEOM* list = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            unsigned short add = REH2_REGISTER_MESSAGE("Camera_Add", 3852);
            list->SendCommand(add, (void*)ConvPtr(camera), 0);
        }
        else
            g_pSysInterface->m_currentRender->AddCamera(camera, 100000.0f);
    }
}

void ZItemState::SetItemGeometry(ZItemTemplate*, ZItem* item)
{
    if (m_onlyVisible && !(item->m_pBaseGeom->Control() & BaseGeomControl::InDrawSet))
        return;
    ZGEOM* owner = item->GetItemOwner();
    ZGEOM* transform = 0;
    // Both releases pass the previous AddSound3d result to the geometry resolver.
    ZGEOM* sound = g_pSysInterface->m_engine->GeomRefToPtr(m_soundObject);
    delete sound;
    m_soundObject = 0;
    if (m_sound && owner)
    {
        ZGROUP* group;
        if (!m_keepSoundInItem)
            group = owner->Parent()->m_pBaseGeom->GetOwnerRoom();
        else
            group = item;
        float matrix[9], position[3];
        item->GetRootTM(matrix, position);
        group->GetLocalMatPos(matrix, position);
        m_soundObject = group->AddSound3d(matrix, position, m_sound, 0,
            g_pSysInterface->m_engine->GeomPtrToRef(owner), 0);
    }
    ZGEOM* source = GetUseGeom(item);
    if (source)
        transform = m_geom;
    else
        source = m_geom;
    ZGEOM* geom = 0;
    if (source->IsDerivedFrom(ZItemTemplate::TypeID))
        geom = static_cast<ZItemTemplate*>(source)->CreateItem(g_pSysInterface->m_engine->m_pRoot);
    else if (m_destination == ITEM)
    {
        geom = item->GetMarkedGeom(objectName(source));
        if (source->m_classInfo->Type() & GeomType::Group)
        {
            delete geom;
            geom = 0;
        }
        if (!geom)
        {
            geom = source->DuplicateToResource(item, GeomResourceId::Item, 0, 0, true);
            geom->MakeActive();
        }
        else
            geom->CopyEvents(source);
    }
    else if (m_destination == PARENT)
        geom = source->DuplicateToResource(static_cast<ZGROUP*>(item->Parent()),
            GeomResourceId::Item, 0, 0, true);
    else if (m_destination == OWNER)
        geom = source->DuplicateToResource(item->m_pBaseGeom->GetOwner(true),
            GeomResourceId::Item, 0, 0, true);
    else if (m_destination == ROOT)
        geom = source->DuplicateToResource(g_pSysInterface->m_engine->m_pRoot,
            GeomResourceId::Item, 0, 0, true);
    geom->m_pBaseGeom->SetControl(0, BaseGeomControl::EventsInitialized);
    if (m_destination != ITEM)
        geom->MakeActive();
    RemoveItemState(geom);
    float matrix[9], position[3];
    if (transform)
        transform->m_pBaseGeom->GetMatPos(matrix, position);
    else
        geom->m_pBaseGeom->GetMatPos(matrix, position);
    if (m_isMain)
        item->SetMain(g_pSysInterface->m_engine->GeomPtrToRef(geom));
    if (m_destination != ITEM)
    {
        item->GetRootMatPos(matrix, position);
        geom->SetRootTM(matrix, position);
    }
    else
        geom->SetMatPos(matrix, position);
    if (m_autoRemove)
        item->m_autoRemoveGeoms->Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
    if (m_reuseStateGeom)
        item->m_reusableGeoms->Add(g_pSysInterface->m_engine->GeomPtrToRef(geom));
    for (ZBaseGeom* child = geom->m_pBaseGeom; child; geom->RecurGetNext((const ZBaseGeom**)&child))
    {
        if (!(child->Control() & BaseGeomControl::EventsInitialized))
        {
            InitItemChild(child);
            if (child->GetType() & GeomType::Camera)
                EnableCamera(static_cast<ZCAMERA*>(child->m_pExtraGeom));
        }
        child->SendCommand(m_create, item, 0);
    }
    if (m_deactivateTime != 0.0f)
        item->AddDeactivate(g_pSysInterface->m_engine->GeomPtrToRef(geom),
            g_pSysInterface->m_frameTime + m_deactivateTime);
}

// Earlier Windows warns about the weapon type, missing ammo and missing
// projectile or cartridge. Both retail methods retain two item and template
// queries in source order. The earlier varargs calls evaluate them in reverse.
ZGEOM* ZItemStateProjectile::GetUseGeom(ZItem* item)
{
    if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        (char*)item->CalcTotalName(true), item->GetItemTemplate();
        return 0;
    }
    ZItemTemplateAmmo* ammo = static_cast<ZItemWeapon*>(item)->GetAmmoTemplate();
    if (!ammo)
    {
        (char*)item->CalcTotalName(true), item->GetItemTemplate();
        return 0;
    }
    return ammo->GetProjectile();
}

ZGEOM* ZItemStateCartridge::GetUseGeom(ZItem* item)
{
    if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        (char*)item->CalcTotalName(true), item->GetItemTemplate();
        return 0;
    }
    ZItemTemplateAmmo* ammo = static_cast<ZItemWeapon*>(item)->GetAmmoTemplate();
    if (!ammo)
    {
        (char*)item->CalcTotalName(true), item->GetItemTemplate();
        return 0;
    }
    return ammo->GetCartridge();
}
