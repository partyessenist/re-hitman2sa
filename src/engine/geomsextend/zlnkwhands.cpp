#define REH2_OUT_OF_LINE_TIME_SUBTRACTION
#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zlnkwhands.cpp"

#include "engine/system/module_debug.h"
#include "engine/geomsextend/zlnkwhands_inline.h"
#include "engine/eventsbase/inventory.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zstring.h"
#include "zlnkwhandsactions.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/ccom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/drawing/zbonemodifybase_inline.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/timetype_math.inl"
#include "itemvelocity.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include <string.h>
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/geomsextend/zplayer.h"
#include "engine/dynamics/rigidbody_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZLNKWHANDS_ClassInfo("ZLNKWHANDS", sizeof(ZLNKWHANDS), "ZCTRLIKLNKOBJ", ZLNKWHANDS::TypeID, 0, 0,
    ZGEOMAllocator<ZLNKWHANDS>::AllocOne);

ZIKHAND::ZIKHAND(unsigned int bone, const ZIKLNKOBJ* owner)
    : m_target(owner)
{
    m_offset[0] = m_offset[2] = 0.0f;
    if (bone == BoneId::LEFT_HAND)
    {
        m_offset[1] = -4.0f;
        m_message = REH2_REGISTER_MESSAGE("MSG_INVERTORYSETACTIVELEFT", 19);
    }
    else
    {
        m_offset[1] = 0.0f;
        m_message = REH2_REGISTER_MESSAGE("MSG_INVERTORYSETACTIVERIGHT", 22);
    }
    m_bone = bone;
    m_item = 0;
    m_attached = false;
}

bool ZIKHAND::Save(ZSaveGame* game, const ZIKLNKOBJ* owner)
{
    m_target.Save(game, owner);
    game->Add(&m_item, sizeof(m_item) + sizeof(m_attached));
    game->Add(m_offset, sizeof(m_offset));
    return true;
}

bool ZIKHAND::Load(ZLoadGame* game, const ZIKLNKOBJ* owner)
{
    m_target.Load(game, owner);
    game->Get(&m_item, sizeof(m_item) + sizeof(m_attached));
    game->Get(m_offset, sizeof(m_offset));
    return true;
}

int ZIKHAND::GetItemType() const
{
    ZItem* item = GetItem();
    int type = IH_NONE;
    if (item)
    {
        ZItemTemplate* info = item->GetItemTemplate();
        if (info)
            type = info->GetItemHands();
    }
    return type;
}

void ZIKHAND::SetTarget(ZIKLNKOBJ* owner, const float* matrix, const float* position,
                        float time, ZTARGET::CallBack callback)
{
    m_target.CallBackAndRemove(owner);
    m_target.SetMatPosGeom(matrix, position, 0);
    m_target.SetCallBack(callback);
    m_target.SetTime(time, false);
    m_target.Enable(true);
}

void ZIKHAND::GetOffset(float* offset, ZItem* item)
{
    vcpy(offset, m_offset);
    if (m_bone == BoneId::LEFT_HAND &&
        (!stricmp(objectName(item), "PillGlassPoison") || !stricmp(objectName(item), "Poison")))
        vset(offset, 0.0f, -8.0f, 0.0f);
}

void ZIKHAND::PlaceItem(ZIKLNKOBJ* owner, ZItem* item)
{
    float matrix[9], offset[3], position[3];
    owner->GetIKBoneMatPos(owner->GetBoneNrFromId((unsigned char)m_bone), matrix, position);
    owner->GetRootMatPos(matrix, position);
    item->Parent()->GetLocalMatPos(matrix, position);
    GetOffset(offset, item);
    vmmul(offset, matrix);
    vadd(position, offset);
    item->Place(matrix, position);
}

REF ZIKHAND::AttachItem(ZIKLNKOBJ* owner, REF ref)
{
    if (ref && ref == m_item)
        return m_item;

    ZItem* item = REH2_RESOLVE_ITEM(ref);
    if (item)
    {
        m_attached = true;
        item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(owner),
                           static_cast<ZGROUP*>(owner->Parent()), true);
        float offset[3];
        GetOffset(offset, item);
        owner->AttachBaseGeomToBone(item->m_pBaseGeom, m_bone, 0, offset);
        item->m_pBaseGeom->SetOwnerDraw(true);
    }
    else
    {
        item = REH2_RESOLVE_ITEM(m_item);
        if (!item)
            return 0;
        owner->DetachBaseGeomFromBone(item->m_pBaseGeom, m_bone);
        item->m_pBaseGeom->SetOwnerDraw(false);
        PlaceItem(owner, item);
        m_attached = false;
        ref = 0;
    }

    if (ref)
        owner->SendCommand(m_message, reinterpret_cast<void*>(ref), 0);
    else
        owner->SendCommand(m_message, reinterpret_cast<void*>(2), 0);
    REF previous = m_item;
    m_item = ref;
    return previous;
}

void ZIKHAND::Reset()
{
    m_target.Clear();
    m_item = 0;
}

ZItem* ZIKHAND::GetItem() const
{
    if (!m_attached)
        return 0;
    return REH2_RESOLVE_ITEM(m_item);
}

void ZIKHAND::SlipItem(ZIKLNKOBJ* owner)
{
    if (GetItem())
        AttachItem(owner, 0);
}

ZLNKWHANDS::ZLNKWHANDS(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCTRLIKLNKOBJ(info, name, base), m_aim(this),
      m_left(BoneId::LEFT_HAND, this), m_right(BoneId::RIGHT_HAND, this)
{
    m_damageMult[DamageSlot::Torso] = 4.0f;
    m_damageMult[DamageSlot::Head] = 10.0f;
    m_damageMult[DamageSlot::Face] = 15.0f;
    m_dialog = false;
    m_aimDisabled = false;
    m_inventoryList = 0;
    m_recoil = 0.0f;
    m_hitAnimation = 0;
    m_extraPrecision = 0.0f;
    m_damageMult[DamageSlot::Unassigned] = 1.0f;
    m_damageMult[DamageSlot::LeftArm] = 1.0f;
    m_damageMult[DamageSlot::RightArm] = 1.0f;
    m_damageMult[DamageSlot::LeftLeg] = 1.0f;
    m_damageMult[DamageSlot::RightLeg] = 1.0f;
    m_damageMult[DamageSlot::LeftHand] = 1.0f;
    m_damageMult[DamageSlot::RightHand] = 1.0f;
    vset(m_aimPosition, 0.0f, 0.0f, 0.0f);
    vset(m_aimTarget, 0.0f, 0.0f, 0.0f);
    vset(m_targetVelocity, 0.0f, 0.0f, 0.0f);
    m_lastAimTime = 0.0f;

    m_pushButton = REH2_REGISTER_MESSAGE("MSG_PUSHBUTTON", 189);
    m_drop = REH2_REGISTER_MESSAGE("MSG_DROPITEM", 190);
    m_use = REH2_REGISTER_MESSAGE("MSG_USEITEM", 191);
    m_pickup = REH2_REGISTER_MESSAGE("MSG_PICKUPITEM", 192);
    m_canPickup = REH2_REGISTER_MESSAGE("MSG_CANPICKUPITEM", 193);
    m_activateObject = REH2_REGISTER_MESSAGE("ActivateObject", 194);
    m_reloadMessage = REH2_REGISTER_MESSAGE("MSG_RELOADWEAPON", 195);
    m_calcMats = REH2_REGISTER_MESSAGE("MSG_CALCMATS", 198);
}

ZLNKWHANDS::~ZLNKWHANDS()
{
}

void ZLNKWHANDS::ClassInit()
{
    ZIKLNKOBJ::ClassInit();
}

void ZLNKWHANDS::ClassInit2()
{
    ZIKLNKOBJ::ClassInit2();
    m_inventoryList = static_cast<CInventory*>(GetEventData("Inventory"));
}

void ZLNKWHANDS::CopyDataBlock(DBLK* block)
{
    ZCTRLIKLNKOBJ::CopyDataBlock(block);
    if (block->GetType() == DataTag::Long)
    {
        int unused;
        block->Get(&unused, 1);
        if (block->GetType() == DataTag::String)
        {
            char* name;
            block->Get(&name);
            m_meshName = name;
        }
        block->NextBlock();
    }
}

bool ZLNKWHANDS::Save(ZSaveGame* game)
{
    ZCTRLIKLNKOBJ::Save(game);
    m_aim.Save(game, this);
    m_right.Save(game, this);
    m_left.Save(game, this);
    game->Add(m_aimPosition, sizeof(m_aimPosition));
    game->Add(m_aimTarget, sizeof(m_aimTarget));
    game->Add(m_targetVelocity, sizeof(m_targetVelocity));
    game->Add(&m_aimDisabled, sizeof(m_aimDisabled));
    game->Add(&m_aimInPosition, sizeof(m_aimInPosition));
    *game << m_recoil;
    return true;
}

bool ZLNKWHANDS::Load(ZLoadGame* game)
{
    ZCTRLIKLNKOBJ::Load(game);
    m_aim.Load(game, this);
    m_right.Load(game, this);
    m_left.Load(game, this);
    game->Get(m_aimPosition, sizeof(m_aimPosition));
    game->Get(m_aimTarget, sizeof(m_aimTarget));
    game->Get(m_targetVelocity, sizeof(m_targetVelocity));
    game->Get(&m_aimDisabled, sizeof(m_aimDisabled));
    game->Get(&m_aimInPosition, sizeof(m_aimInPosition));
    *game >> m_recoil;
    return true;
}

void ZLNKWHANDS::Load2()
{
    ZGEOM::Load2();
    m_inventoryList = static_cast<CInventory*>(GetEventData("Inventory"));
}

void ZLNKWHANDS::Reset()
{
    ZIKLNKOBJ::Reset();
    m_aim.Clear();
    vset(m_aimPosition, 0.0f, 0.0f, 0.0f);
    vset(m_aimTarget, 0.0f, 0.0f, 0.0f);
    vset(m_targetVelocity, 0.0f, 0.0f, 0.0f);
    m_aimInPosition = false;
    m_recoil = 1.0f;
}

void ZLNKWHANDS::ResetTargets()
{
    ZIKLNKOBJ::ResetTargets();
}

void ZLNKWHANDS::RemoveTargets()
{
    ZIKLNKOBJ::RemoveTargets();
}

void ZLNKWHANDS::UpdateTargets()
{
    ZIKLNKOBJ::UpdateTargets();
    UpdateAimTarget();
    m_left.m_target.Update(this);
    m_right.m_target.Update(this);
}

void ZLNKWHANDS::UpdateItemActions()
{
    ModuleDebugBreak();
}

// PS2 invokes ZActionGetItem::SetItem for each of the six IDs with a reference.
static inline void SetActionItem(ZLnkAction* action, ZItem* item)
{
    static_cast<ZActionGetItem*>(action)->SetItem(item);
}

void ZLNKWHANDS::AddAction(int id, unsigned int ref)
{
    ZItem* item = REH2_RESOLVE_ITEM(ref);
    ZLnkAction* action;
    // Keep the action families separate. VC6 then emits a direct jump table.
    switch (id)
    {
    case HandAction::PushLeft: case HandAction::PushRight:
        action = CreateLnkAction(id);
        SetActionItem(action, item);
        break;
    case HandAction::PickupLeft: case HandAction::PickupRight:
        action = CreateLnkAction(id);
        SetActionItem(action, item);
        break;
    case HandAction::PutLeft: case HandAction::PutRight:
        action = CreateLnkAction(id);
        break;
    case HandAction::GetLeft:
        action = CreateLnkAction(id);
        SetActionItem(action, item);
        break;
    case HandAction::GetRight:
        action = CreateLnkAction(id);
        SetActionItem(action, item);
        break;
    case HandAction::DropLeft: case HandAction::DropRight:
        action = CreateLnkAction(id);
        break;
    case HandAction::SwapItems:
        action = CreateLnkAction(id);
        break;
    case HandAction::ReloadLeft: case HandAction::ReloadRight:
        action = CreateLnkAction(id);
        break;
    case HandAction::ChamberRight: case HandAction::ChamberLeft:
        action = CreateLnkAction(id);
        break;
    default:
        // Both builds assume this diagnostic never returns for an invalid ID.
        ModuleDebugBreak();
        break;
    }
    AddActionToQueue(action);
}

// Only the chamber array extends past Shotgun. The reload action
// takes the pump gun and launcher from two separate slots.
namespace ReloadAnim
{
    enum { LeftGun, RightGun, Rifle, Shotgun, Pumpgun, Rpg };
}

namespace AimAnim
{
    enum { Rifle, Two, Gun, Rpg };
}

ZLnkAction* ZLNKWHANDS::CreateLnkAction(unsigned int id)
{
    switch (id)
    {
    case HandAction::GetLeft:
        return new ZActionGetItem(HandAction::GetLeft, this, &m_left, m_pullItem[0], m_putGunA[0]);
    case HandAction::GetRight:
        return new ZActionGetItem(HandAction::GetRight, this, &m_right, m_pullItem[1], m_pullGun[1]);
    case HandAction::PutLeft:
        return new ZActionPutItem(HandAction::PutLeft, this, &m_left, m_putGunA[0], m_putGunB[0]);
    case HandAction::PutRight:
        return new ZActionPutItem(HandAction::PutRight, this, &m_right, m_putGunA[1], m_putGunB[1]);
    case HandAction::DropLeft:
        return new ZActionDropItem(HandAction::DropLeft, this, &m_left, m_dropItem[0]);
    case HandAction::DropRight:
        return new ZActionDropItem(HandAction::DropRight, this, &m_right, m_dropItem[1]);
    case HandAction::PickupLeft:
        return new ZActionPickupItem(HandAction::PickupLeft, this, &m_left, m_pickUp[0], false);
    case HandAction::PickupRight:
        return new ZActionPickupItem(HandAction::PickupRight, this, &m_right, m_pickUp[1], false);
    case HandAction::SwapItems:
        return new ZActionSwapItems(HandAction::SwapItems, this, &m_right, &m_left, m_swapHands);
    case HandAction::PushLeft:
        return new ZActionPushButton(HandAction::PushLeft, this, &m_left, m_action[0]);
    case HandAction::PushRight:
        return new ZActionPushButton(HandAction::PushRight, this, &m_right, m_action[1]);
    case HandAction::ReloadRight:
        return new ZActionReloadItem(HandAction::ReloadRight, this, &m_right,
            m_reload[ReloadAnim::RightGun], m_reload[ReloadAnim::Rifle],
            m_reload[ReloadAnim::Shotgun], m_reloadPumpgun,
            m_reloadRpg);
    case HandAction::ReloadLeft:
        return new ZActionReloadItem(HandAction::ReloadLeft, this, &m_left,
            m_reload[ReloadAnim::LeftGun], m_reload[ReloadAnim::Rifle],
            m_reload[ReloadAnim::Shotgun], m_reloadPumpgun,
            m_reloadRpg);
    case HandAction::ChamberRight:
        return new ZActionChamberItem(HandAction::ChamberRight, this, &m_right,
            m_chamber[ReloadAnim::RightGun], m_chamber[ReloadAnim::Rifle],
            m_chamber[ReloadAnim::Shotgun], m_chamber[ReloadAnim::Pumpgun],
            m_chamber[ReloadAnim::Rpg], m_getItem);
    case HandAction::ChamberLeft:
        return new ZActionChamberItem(HandAction::ChamberLeft, this, &m_left,
            m_chamber[ReloadAnim::LeftGun], m_chamber[ReloadAnim::Rifle],
            m_chamber[ReloadAnim::Shotgun], m_chamber[ReloadAnim::Pumpgun],
            m_chamber[ReloadAnim::Rpg], m_getItem);
    default:
        return 0;
    }
}

void ZLNKWHANDS::ActionPickupItem(ZItem* item, unsigned int id, ZLNKWHANDS* owner,
                                 ZIKHAND* hand, AnimHeader* anim, bool full)
{
    ZActionPickupItem* action = new ZActionPickupItem(id, owner, hand, anim, full);
    action->SetItem(item);
    AddActionToQueue(action);
}

inline void ZLNKWHANDS::ReleaseRightItem()
{
    ZItem* item = m_right.GetItem();
    if (item)
    {
        item->SetState(IS_HIDE, 0);
        m_right.m_target.Remove(this, 0.0f, 0);
        m_right.AttachItem(this, 0);
    }
}

unsigned int ZLNKWHANDS::GetAttachedItemBoneId(ZItem* item)
{
    if (m_left.GetItem() == item)
        return m_left.m_bone;
    if (m_right.GetItem() == item)
        return m_right.m_bone;
    return 0;
}

ZItem* ZLNKWHANDS::GetLHandItem() const
{
    return m_left.GetItem();
}

ZItem* ZLNKWHANDS::GetRHandItem() const
{
    return m_right.GetItem();
}

ZItemWeapon* ZLNKWHANDS::GetRHandWeapon() const
{
    ZItem* item = m_right.GetItem();
    if (!item)
        return 0;
    return item->IsDerivedFrom(ZItemWeapon::TypeID) ? static_cast<ZItemWeapon*>(item) : 0;
}

ZItemWeapon* ZLNKWHANDS::GetLHandWeapon() const
{
    ZItem* item = m_left.GetItem();
    if (!item)
        return 0;
    return item->IsDerivedFrom(ZItemWeapon::TypeID) ? static_cast<ZItemWeapon*>(item) : 0;
}

void ZLNKWHANDS::SetLHandItemState(ITEMSTATE state)
{
    ZItem* item = GetLHandItem();
    if (item)
        item->SetState(state, 0);
}

void ZLNKWHANDS::SetRHandItemState(ITEMSTATE state)
{
    ZItem* item = GetRHandItem();
    if (item)
        item->SetState(state, 0);
}

int ZLNKWHANDS::GetLHandItemType() const
{
    return m_left.GetItemType();
}

int ZLNKWHANDS::GetRHandItemType() const
{
    return m_right.GetItemType();
}

void ZLNKWHANDS::AttachLHandItem(unsigned int ref)
{
    m_left.AttachItem(this, ref);
}

void ZLNKWHANDS::AttachRHandItem(unsigned int ref)
{
    m_right.AttachItem(this, ref);
}

inline void ZLNKWHANDS::DropPreviousItem(HandSide side)
{
    ZItem* previous = HandForDrop(side).GetItem();
    if (previous)
    {
        HandForDrop(side).m_target.Remove(this, 0.0f, 0);
        HandForDrop(side).AttachItem(this, 0);
        previous->SetState(IS_NORMAL, 0);
        LetItemFall(previous);
    }
}

void ZLNKWHANDS::ForceLHandItem(ZItem* item, bool force)
{
    int type = GetLHandItemType();
    if (!force && type != IH_NONE)
    {
        // Both platforms release the right item in the one-handed left path.
        if (type == IH_ONEHANDED)
            ReleaseRightItem();
        else
            DropPreviousItem(LeftHand);
    }
    else
        AttachForcedItem(item, LeftHand);
}

void ZLNKWHANDS::ForceRHandItem(ZItem* item, bool force)
{
    int type = GetRHandItemType();
    if (!force && type != IH_NONE)
    {
        if (type == IH_ONEHANDED)
            ReleaseRightItem();
        else
            DropPreviousItem(RightHand);
    }
    else
        AttachForcedItem(item, RightHand);
}

void ZLNKWHANDS::EmptyHands()
{
    ForceLHandItem(0, false);
    ForceRHandItem(0, false);
}

void ZLNKWHANDS::SlipRHandItem()
{
    m_right.SlipItem(this);
}

void ZLNKWHANDS::SlipLHandItem()
{
    m_left.SlipItem(this);
}

void ZLNKWHANDS::DestroyRHandItem()
{
    ZItem* item = GetRHandItem();
    ForceRHandItem(0, true);
    item->SetState(IS_NORMAL, 0);
    item->SetItemOwner(0, 0, true);
    delete item;
}

void ZLNKWHANDS::DestroyLHandItem()
{
    ZItem* item = GetLHandItem();
    ForceLHandItem(0, true);
    item->SetState(IS_NORMAL, 0);
    item->SetItemOwner(0, 0, true);
    delete item;
}

void ZLNKWHANDS::SetAimInPosition(bool enabled)
{
    m_aimInPosition = enabled;
}

bool ZLNKWHANDS::CheckRHandFireTarget()
{
    float direction[3];
    if (m_right.m_attached)
    {
        ZItemWeapon* weapon = GetRHandWeapon();
        if (weapon)
        {
            float start[3];
            ZGEOM* muzzle = weapon->GetMuzzleExitPos();
            if (muzzle)
            {
                ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_aim.Geom());
                if (target)
                {
                    vcpy(start, muzzle->m_pBaseGeom->Pos());
                    weapon->GetRootPoint(start);
                    OriginInRoot(direction, target);
                    vsub(direction, start);
                    COLI hit;
                    vcpy(hit.lp, start);
                    vcpy(hit.ln, direction);
                    g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                        &hit, GT_StdObjs, GeomCollision::Shot, -1, true, false);
                    return hit.ColiRef == m_aim.Geom();
                }
            }
        }
    }
    return false;
}

unsigned int ZLNKWHANDS::GetRHandFireTarget()
{
    if (m_right.m_attached)
    {
        ZItemWeapon* weapon = GetRHandWeapon();
        if (weapon)
        {
            float target[3];
            if (m_aim.GetPos(target))
            {
                GetRootPoint(target);
                weapon->SetTarget(target);
                ZGEOM* muzzle = weapon->GetMuzzleExitPos();
                if (muzzle)
                {
                    float start[3];
                    vcpy(start, muzzle->m_pBaseGeom->Pos());
                    weapon->GetRootPoint(start);
                    float direction[3];
                    vsub(direction, target, start);
                    vsetlen(direction, 10000.0f);
                    COLI hit;
                    vcpy(hit.lp, start);
                    vcpy(hit.ln, direction);
                    if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                        &hit, GT_StdObjs, GeomCollision::Shot, -1, true, false))
                        return hit.ColiRef;
                }
            }
        }
    }
    return 0;
}

void ZLNKWHANDS::CallBackItemAction()
{
    ModuleDebugBreak();
}

void ZLNKWHANDS::LetItemFall(ZItem* item)
{
    PerformDrop(item);
}

ZItemAmmo* ZLNKWHANDS::GetInventoryAmmoFor(ZItemWeapon* item)
{
    if (!m_inventoryList)
        return 0;
    ZItemTemplateWeapon* info = item->GetWeaponTemplate();
    if (!info)
        return 0;
    if (!info->CanHaveMagazines())
        return 0;
    ZItemTemplateAmmo* ammoInfo = info->GetAmmoTemplate(0);
    unsigned int ref = m_inventoryList->GetItemFromItemTemplate(ammoInfo, false);
    if (!ref)
        return 0;
    ZGEOM* ammo = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!ammo)
        return 0;
    return ammo->IsDerivedFrom(ZItemAmmo::TypeID) ? static_cast<ZItemAmmo*>(ammo) : 0;
}

int ZLNKWHANDS::GetAmmoFor(ZItemWeapon* item)
{
    if (g_pSysInterface->m_engine->m_bInfAmmo)
        return 999;
    ZItemTemplateWeapon* info = item->GetWeaponTemplate();
    if (info && !info->CanHaveMagazines() && !info->CanFireProjectiles())
        return 999;
    ZItemAmmo* ammo = GetInventoryAmmoFor(item);
    if (!ammo)
        return 0;
    if (!ammo->IsDerivedFrom(ZItemAmmo::TypeID))
        return 0;
    return ammo->GetNrProjectiles();
}

void ZLNKWHANDS::SetAmmoFor(ZItemWeapon* item, int count)
{
    if (count < 0)
    {
        static_cast<char*>(item->CalcTotalName(true));
        count = 0;
    }
    ZItemAmmo* ammo = GetInventoryAmmoFor(item);
    if (ammo)
        ammo->SetNrProjectiles(count);
}

void ZLNKWHANDS::ReloadItem(ZItem* item)
{
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
    int reserve = GetAmmoFor(weapon);
    int capacity = weapon->GetProjectilesPerMagazine();
    int loaded = weapon->GetProjectilesInMagazine();
    int transfer = ReloadTransfer(capacity, reserve, loaded);
    SetAmmoFor(weapon, reserve - transfer);
    weapon->SetProjectilesInMagazine(loaded + transfer);
    weapon->SetBulletInChamber(true);
}

void ZLNKWHANDS::SetLHandIKTarget(const float* matrix, const float* position, float time,
                                    ZTARGET::CallBack callback)
{
    m_left.SetTarget(this, matrix, position, time, callback);
}

void ZLNKWHANDS::SetRHandIKTarget(const float* matrix, const float* position, float time,
                                    ZTARGET::CallBack callback)
{
    m_right.SetTarget(this, matrix, position, time, callback);
}

void ZLNKWHANDS::RemoveLHandIKTarget(float time, ZTARGET::CallBack callback)
{
    m_left.m_target.Remove(this, time, callback);
}

void ZLNKWHANDS::RemoveRHandIKTarget(float time, ZTARGET::CallBack callback)
{
    m_right.m_target.Remove(this, time, callback);
}

void ZLNKWHANDS::RemoveAimTarget(float time, ZTARGET::CallBack callback)
{
    if (m_aimDisabled)
        return;

    if (GetBoneControl(RHandBoneIndex()) & ZBoneAnim::RemoveAimImmediately)
        time = 0.0f;
    ZItemWeapon* item = GetRHandWeapon();
    if (item)
    {
        float zero[3];
        vset(zero, 0.0f, 0.0f, 0.0f);
        item->SetTarget(zero);
    }
    m_aim.SetCallBack(callback);
    if (!time)
    {
        m_aim.SetTime(0.0f, true);
        UpdateAimTarget();
    }
    else if (!m_aim.Removing())
        m_aim.SetTime(time, true);
}

unsigned int ZLNKWHANDS::BoneAnimCallBackToId(BoneAnimCallBack)
{
    return 0;
}

ZLNKOBJ::BoneAnimCallBack ZLNKWHANDS::BoneAnimIdToCallBack(unsigned int)
{
    return 0;
}

bool ZLNKWHANDS::UpdateAimTarget()
{
    m_aimInPosition = false;
    if (!m_aim.IsEnabled())
        return false;
    float weight = m_aim.GetTimePrc();
    if (weight == 1.0f)
        m_aimInPosition = true;
    float point[3];
    float previous[3];
    float origin[3];
    vcpy(point, m_aim.Pos());
    unsigned int ref = m_aim.Geom();
    ZItemWeapon* weapon = GetRHandWeapon();
    if (weapon)
        m_muzzleVelocity = weapon->GetWeaponTemplate()->GetMuzzleVelocity();
    else
        m_muzzleVelocity = 10000.0f;

    if (ref)
    {
        float next[3];
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        if (target)
        {
            // One revolution spans 6433 whole TIMETYPE ticks.
            float angle = (float)((__int64)(g_pSysInterface->m_frameTime.secs * 2) % 6433) / 1024.0f;
            float offset[3];
            vset(offset, fast_cos(angle) * 10.0f, fast_sin(angle) * 30.0f + 10.0f, 0.0f);
            vmmul(offset, target->Parent()->m_pBaseGeom->Mat());
            if (m_flags & AimFrozen)
            {
                m_aimInPosition = false;
                vcpy(point, m_aimPosition);
            }
            else
            {
                if (target->IsDerivedFrom(ZIKLNKOBJ::TypeID))
                {
                    float matrix[9], center[3];
                    static_cast<ZIKLNKOBJ*>(target)->GetRootCenter(matrix, center);
                    vmmul(point, matrix);
                    vadd(point, center);
                }
                else
                    target->GetRootPoint(point);

                float velocity[3];
                vsub(velocity, point, m_aimPosition);
                float elapsed = AsSeconds(g_pSysInterface->m_frameTime - m_lastAimTime);
                vcpy(m_aimPosition, point);
                vcpy(origin, point);
                GetLocalPoint(origin);
                float distance = vlen(origin);
                if (elapsed != 0.0f)
                    vscalar(velocity, 1.0f / elapsed);
                else
                    vset(velocity, 0.0f, 0.0f, 0.0f);
                vaddscalar(point, velocity, distance / m_muzzleVelocity);
                vcpy(m_targetVelocity, velocity);
                m_lastAimTime = AsSeconds(g_pSysInterface->m_frameTime);
            }

            vadd(point, offset);
            OriginInRoot(origin, this);
            vsub(previous, m_aimTarget, origin);
            vsub(point, origin);
            vcpy(next, point);
            if (!vangpul(next, previous, point, 0.104719758f))
                m_aimInPosition = false;
            vadd(point, next, origin);
            vcpy(m_aimTarget, point);
            GetLocalPoint(point);
        }
    }

    if (weapon)
    {
        float position[3];
        vcpy(position, point);
        GetRootPoint(position);
        weapon->SetTarget(position);
        ZItemWeapon* left = GetLHandWeapon();
        if (left)
            left->SetTarget(position);
    }

    if (m_recoil != 0.0f)
    {
        ZItemWeapon* item = GetRHandWeapon();
        if (item)
        {
            float recoil = item->GetWeaponTemplate()->GetRecoil();
            if (recoil < 0.5f)
                recoil = 0.5f;
            float length = vnorm(point);
            point[1] += recoil * m_recoil * 0.1f;
            vnorm(point);
            vscalar(point, length);
        }
        m_recoil *= 0.6f;
        if (m_recoil < 0.1f)
            m_recoil = 0.0f;
    }

    if (!InCutSequence())
    {
        bool removing = m_aim.Removing();
        m_boneModifier->SetAimTarget(weight, point, removing);
    }
    m_aim.CallBackIfTime(this);
    return true;
}

AnimHeader* ZLNKWHANDS::GetAimAnim() const
{
    ZItemWeapon* right = GetRHandWeapon();
    ZItemWeapon* left = GetLHandWeapon();
    if (!right)
        return m_pointRight;

    switch (right->GetWeaponTemplate()->GetWeaponType())
    {
    case ZItemTemplateWeapon::Pistol:
    case ZItemTemplateWeapon::Revolver:
        if (left && left->IsDerivedFrom(ZItemWeapon::TypeID) &&
            (left->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Revolver ||
             left->GetWeaponTemplate()->GetWeaponType() == ZItemTemplateWeapon::Pistol))
            return m_aimAnims[AimAnim::Two];
        break;
    case ZItemTemplateWeapon::SubMachineGun:
    case ZItemTemplateWeapon::MachineGun:
    case ZItemTemplateWeapon::Rifle:
    case ZItemTemplateWeapon::PumpGun:
    case ZItemTemplateWeapon::ShotGun:
        return m_aimAnims[AimAnim::Rifle];
    case ZItemTemplateWeapon::RocketLauncher:
        return m_aimAnims[AimAnim::Rpg];
    }
    return m_aimAnims[AimAnim::Gun];
}

void ZLNKWHANDS::FireShotNotify()
{
    if (m_recoil < 0.3f)
        m_recoil = 1.0f;
}

int ZLNKWHANDS::ClassCommand(unsigned short command, void* data)
{
    ZItem* item = 0;
    ZItemTemplate* info = 0;
    int ref = 0;
    CCom* params = static_cast<CCom*>(data);
    if (command != m_calcMats &&
        (command == m_drop || command == m_use || command == m_canPickup ||
         command == m_pickup || command == m_reloadMessage || command == m_pushButton))
    {
        ref = CComRead(params, "rItem");
        item = REH2_RESOLVE_ITEM(ref);
        if (item)
            info = item->GetItemTemplate();
        if (command == m_canPickup)
            params->SetVal("lGrey", 1);
        if (command == m_pickup && info)
            SendCommand(this, REH2_REGISTER_MESSAGE("SCR_PICKUPITEM", 1196), const_cast<char*>(objectName(info)));
    }
    if (command == m_drop)
    {
        ControlDrop(item);
        return 0;
    }
    if (command == m_pushButton)
    {
        ControlPushButton(item);
        return 0;
    }
    if (command == m_use)
    {
        REFTAB* items = reinterpret_cast<REFTAB*>(static_cast<int>(CComRead(params, "lItems")));
        int type = CComRead(params, "lItemType");
        if (!items || !items->Count())
            return 0;
        unsigned int first = items->GetRefNr(0);
        unsigned int second = 0;
        if (items->Count() == 2)
            second = items->GetRefNr(1);
        if (type == 2)
        {
            if (second)
                ControlUseTwo(first, second);
            else
                ControlUseOneExtra(first);
        }
        else
            ControlUseOneAlone(first);
        return 0;
    }
    if ((command == m_pickup || command == m_canPickup) && info->GetItemHands())
    {
        float matrix[9], position[3], pelvis[3], root[9], delta[3];
        ZGEOM* owner = item->GetItemOwner();
        if (owner && owner->IsDerivedFrom(ZLNKWHANDS::TypeID))
        {
            item->GetMainItemRootTM(matrix, position);
            owner->GetRootMatPos(matrix, position);
        }
        else
            item->GetMainItemRootTM(matrix, position);
        GetIKBoneMatPos(PelvisBoneIndex(), root, pelvis);
        GetRootMatPos(root, pelvis);
        GetRootTM(root, delta);
        vsub(delta, position, pelvis);
        vmtmul(delta, root);
        if (delta[1] > -120.0f && delta[1] < 155.0f)
        {
            delta[1] = 0.0f;
            if (command == m_canPickup && vlen2(delta) < 6400.0f)
                params->SetVal("lGrey", 0);
            else
            {
                int action = ControlPickup(item);
                if (action == PickupRightThenSwap)
                {
                    if (CheckActionQueue(HandAction::PickupRight) || CheckActionQueue(HandAction::SwapItems))
                        return 0;
                    AddAction(HandAction::PickupRight, ref);
                    AddAction(HandAction::SwapItems, 0);
                }
                else if (action == PickupLeft)
                {
                    if (CheckActionQueue(HandAction::PickupLeft))
                        return 0;
                    AddAction(HandAction::PickupLeft, ref);
                }
                else if (action == PickupRight)
                {
                    if (CheckActionQueue(HandAction::PickupRight))
                        return 0;
                    AddAction(HandAction::PickupRight, ref);
                }
                else if (action == PickupBySide)
                {
                    if (delta[0] > 0.0f)
                    {
                        if (CheckActionQueue(HandAction::PickupLeft))
                            return 0;
                        AddAction(HandAction::PickupLeft, ref);
                    }
                    else
                    {
                        if (CheckActionQueue(HandAction::PickupRight))
                            return 0;
                        AddAction(HandAction::PickupRight, ref);
                    }
                }
                else if (action == PickupLeftThenPut)
                {
                    if (CheckActionQueue(HandAction::PickupLeft) || CheckActionQueue(HandAction::PutLeft))
                        return 0;
                    AddAction(HandAction::PickupLeft, ref);
                    AddAction(HandAction::PutLeft, 0);
                }
                else if (action == PickupRightThenPut)
                {
                    // Both builds check the left put action before queuing the right one.
                    if (CheckActionQueue(HandAction::PickupRight) || CheckActionQueue(HandAction::PutLeft))
                        return 0;
                    AddAction(HandAction::PickupRight, ref);
                    AddAction(HandAction::PutRight, 0);
                }
            }
        }
    }
    if (command == m_cutSequenceEnd && m_cutSequenceRef == reinterpret_cast<unsigned int>(data) && GetLHandItem())
        GetLHandItem()->Hide(false);
    if (command == m_reloadMessage)
        Reload(item);
    if (!info)
        ZGEOM::ClassCommand(command, data);
    return 0;
}

int ZLNKWHANDS::ControlPickup(ZItem* item)
{
    if (item->m_pBaseGeom->Control() & BaseGeomControl::OwnerDraw)
        ModuleDebugBreak();
    if (CheckActionQueue(HandAction::PickupRight))
        return PickupNoQueue;
    if (CheckActionQueue(HandAction::PickupLeft))
        return PickupNoQueue;

    item->GetItemTemplate();
    if (item->IsDerivedFrom(ZItemContainer::TypeID))
    {
        if (CheckActionQueue(HandAction::PickupLeft))
            return PickupNoQueue;
        ZItem* left = GetLHandItem();
        if (left)
        {
            if (left->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
            {
                if (!CheckActionQueue(HandAction::PutLeft))
                    AddAction(HandAction::PutLeft, 0);
                else
                    return PickupNoQueue;
            }
            else
            {
                if (!CheckActionQueue(HandAction::DropLeft))
                    AddAction(HandAction::DropLeft, 0);
                else
                    return PickupNoQueue;
            }
        }
        return PickupLeft;
    }

    if (CheckActionQueue(HandAction::PickupRight))
        return PickupNoQueue;
    ZItem* right = GetRHandItem();
    if (right)
    {
        if (right->GetItemTemplate()->GetItemHands() == IH_TWOHANDED)
        {
            if (!CheckActionQueue(HandAction::DropRight))
                AddAction(HandAction::DropRight, 0);
            else
                return PickupNoQueue;
        }
        else if (right->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
        {
            if (!CheckActionQueue(HandAction::PutRight))
                AddAction(HandAction::PutRight, 0);
            else
                return PickupNoQueue;
        }
    }
    return PickupRight;
}

void ZLNKWHANDS::ModifyPickupAction(ITEMHANDS&, ITEMHANDS&, ITEMHANDS&, ZItemTemplate*) const
{
}

void ZLNKWHANDS::ControlUseTwo(unsigned int, unsigned int)
{
    ModuleDebugBreak();
}

void ZLNKWHANDS::ControlUseOneExtra(unsigned int)
{
    ModuleDebugBreak();
}

void ZLNKWHANDS::ControlUseOneAlone(unsigned int ref)
{
    ZGEOM* item = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    ZItem* right = GetRHandItem();
    ZItem* left = GetLHandItem();
    if (item == right)
        return;
    if (item && item == left)
    {
        AddAction(HandAction::SwapItems, 0);
        return;
    }
    if (right)
    {
        if (right->GetItemTemplate()->GetItemSize() == ZItemTemplate::Small)
            AddAction(HandAction::PutRight, 0);
        else if (right->GetItemTemplate()->GetItemHands() == IH_TWOHANDED)
            AddAction(HandAction::DropRight, 0);
        else if (!left)
            AddAction(HandAction::SwapItems, 0);
        else
            AddAction(HandAction::DropRight, 0);
    }
    if (ref)
        AddAction(HandAction::GetRight, ref);
}

void ZLNKWHANDS::ControlPushButton(ZGEOM* button)
{
    if (CheckActionQueue(-1))
        return;
    if (!GetLHandItemType())
        AddAction(HandAction::PushLeft, g_pSysInterface->m_engine->GeomPtrToRef(button));
    else
        AddAction(HandAction::PushRight, g_pSysInterface->m_engine->GeomPtrToRef(button));
}

void ZLNKWHANDS::ControlDrop(ZItem* item)
{
    if (item)
    {
        g_pSysInterface->m_engine->GeomPtrToRef(item);
        ZItem* left = GetLHandItem();
        ZItem* right = GetRHandItem();
        if (left == item)
        {
            if (!CheckActionQueue(HandAction::DropLeft))
                AddAction(HandAction::DropLeft, 0);
        }
        else if (right == item)
        {
            if (!CheckActionQueue(HandAction::DropRight))
                AddAction(HandAction::DropRight, 0);
        }
    }
    else if (!CheckActionQueue(HandAction::DropRight))
        AddAction(HandAction::DropRight, 0);
}

static inline void SwapAxes(float* a, float* b)
{
    float temp[3];
    vcpy(temp, b);
    vcpy(b, a);
    vcpy(a, temp);
}

void ZLNKWHANDS::PerformDrop(ZItem* item)
{
    float center[3], size[3], matrix[9], position[3], start[3];
    item->GetCenSizeRecur(center, size, true);
    item->GetItemRootTM(matrix, position);
    vmmul(start, center, matrix);
    vadd(position, start);

    float startMatrix[9];
    GetRootCenter(startMatrix, start);
    SwapAxes(startMatrix, startMatrix + 3);
    SwapAxes(startMatrix + 3, startMatrix + 6);
    float fraction = 0.0f;
    float boundsMax[3], boundsMin[3];
    vset(boundsMax, -1e38f, -1e38f, -1e38f);
    vset(boundsMin, 1e38f, 1e38f, 1e38f);
    float sampleMatrix[9], sampleCenter[3], sampleExtent[3];
    float t;
    for (t = 0.1f; t <= 1.0f; t += 0.1f)
    {
        mpul(sampleMatrix, startMatrix, matrix, t);
        vpul(sampleCenter, start, position, t);
        float farCorner[3];
        vcpy(sampleExtent, size);
        TransformBox(sampleMatrix, sampleExtent);
        vadd(farCorner, sampleCenter, sampleExtent);
        vsub(sampleCenter, sampleExtent);
        vmax(boundsMax, farCorner);
        vmin(boundsMin, sampleCenter);
    }
    float boxSize[3], boxCenter[3], boxMatrix[9];
    vsub(boxSize, boundsMax, boundsMin);
    vscalar(boxSize, 0.5f);
    vsub(boxCenter, boundsMax, boxSize);
    mreset(boxMatrix);

    char buffer[51200];
    ZCollisionBox* box = g_pSysInterface->m_renderer->m_collision->LockCollisionBox(
        buffer, sizeof(buffer));
    box->SetBox(boxMatrix, boxCenter, boxSize);
    box->GetStrips(GeomCollision::Hero);
    for (t = 0.1f; t <= 1.0f; t += 0.1f)
    {
        mpul(sampleMatrix, startMatrix, matrix, t);
        vpul(sampleCenter, start, position, t);
        if (box->CheckBoxCollision(sampleMatrix, sampleCenter, size))
            break;
        fraction = t;
    }
    g_pSysInterface->m_renderer->m_collision->UnlockCollisionBox(box);
    mpul(matrix, startMatrix, matrix, fraction);
    vpul(position, start, position, fraction);
    ZGROUP* owner = m_pBaseGeom->GetOwner(true);
    item->SetItemOwner(0, owner, true);
    vmmul(start, center, matrix);
    vsub(position, start);
    item->SetRootTM(matrix, position);

    ZGEOM* contact = g_pSysInterface->m_engine->GeomRefToPtr(GetContactGeom());
    if (contact && contact->m_pBaseGeom->GetDynamicParent())
    {
        ZGROUP* parent = static_cast<ZGROUP*>(contact->Parent());
        int mask = parent && strstr(objectName(parent), "Truck") ? GeomCollision::Background : GeomCollision::Hero;
        item->SetItemOwner(0, parent, true);
        item->SetRootTM(matrix, position);
        COLI hit;
        vcpy(hit.lp, position);
        vset(hit.ln, 0.0f, -300.0f, 0.0f);
        hit.m_bBothSides = true;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(&hit, GT_StdObjs, mask, -1, true, true))
        {
            if (fast_fabs(matrix[1]) < 0.99f)
            {
                if (matrix[4] > 0.0f)
                    vset(matrix + 3, 0.0f, 1.0f, 0.0f);
                else
                    vset(matrix + 3, 0.0f, -1.0f, 0.0f);
                vcross(matrix + 6, matrix + 3, matrix);
                vnorm(matrix + 6);
                vcross(matrix, matrix + 6, matrix + 3);
            }
            else
                mreset(matrix);
            hit.cp[1] += item->m_pBaseGeom->Size()[0];
            parent->GetLocalMatPos(matrix, hit.cp);
            item->Place(matrix, hit.cp);
            return;
        }
    }

    unsigned int material = item->GetItemTemplate()->GetMaterial();
    ZEventBase* body = item->AddEventRunTime("ZGEOM_QRigidBody", 1);
    if (body)
    {
        REH2_ACTIVATE_ITEM_BODY(body, material, 1664);
        SRigidBodyVelocity velocity;
        item->GetRootTM(velocity.matrix, velocity.position);
        mcpy(velocity.nextMatrix, velocity.matrix);
        float axis[3], rotation[9];
        vrand(axis);
        vnorm(axis);
        mrotaxis(5.0f, axis[0], axis[1], axis[2], rotation);
        mmmul(velocity.nextMatrix, rotation);
        vcpy(velocity.nextPosition, velocity.position);
        velocity.interval = 0.018f;
        body->Call(EventType::Command, &velocity, REH2_REGISTER_MESSAGE("SetVelocity", 1679));
    }
}

int ZLNKWHANDS::GetPickupAction(HANDPICKUP&, HANDPICKUP&, HANDSPICKUP&,
                               ITEMHANDS, ITEMHANDS, ITEMHANDS, bool) const
{
    ModuleDebugBreak();
    return 0;
}

void ZLNKWHANDS::UseItem(ZItem* item, int type)
{
    CCom params;
    REFTAB32 items;
    if (item)
        items.Add(g_pSysInterface->m_engine->GeomPtrToRef(item));
    else
        items.Add(0);
    params.SetVal("lItems", (int)&items);
    params.SetVal("lItemType", type);
    ClassCommand(m_use, &params);
}

void ZLNKWHANDS::DropItem(ZItem* item)
{
    CCom params;
    params.SetVal("rItem", (int)g_pSysInterface->m_engine->GeomPtrToRef(item));
    ClassCommand(m_drop, &params);
}

void ZLNKWHANDS::PickupItem(ZItem* item)
{
    CCom params;
    params.SetVal("rItem", (int)g_pSysInterface->m_engine->GeomPtrToRef(item));
    ClassCommand(m_pickup, &params);
}

void ZLNKWHANDS::PushButton(ZGEOM* item)
{
    CCom params;
    params.SetVal("rItem", (int)g_pSysInterface->m_engine->GeomPtrToRef(item));
    ClassCommand(m_pushButton, &params);
}

void ZLNKWHANDS::Reload(ZItem* item)
{
    if (!GetAmmoFor(static_cast<ZItemWeapon*>(item)))
        return;
    if (item == GetRHandItem())
    {
        if (!CheckActionQueue(HandAction::ReloadRight))
            AddAction(HandAction::ReloadRight, g_pSysInterface->m_engine->GeomPtrToRef(item));
    }
    else if (item == GetLHandItem())
    {
        if (!CheckActionQueue(HandAction::ReloadLeft))
            AddAction(HandAction::ReloadLeft, g_pSysInterface->m_engine->GeomPtrToRef(item));
    }
}

void ZLNKWHANDS::Chamber(ZItem* item)
{
    if (item == GetRHandItem())
    {
        if (!CheckActionQueue(HandAction::ChamberRight))
            AddAction(HandAction::ChamberRight, g_pSysInterface->m_engine->GeomPtrToRef(item));
    }
    else if (item == GetLHandItem())
    {
        if (!CheckActionQueue(HandAction::ChamberLeft))
            AddAction(HandAction::ChamberLeft, g_pSysInterface->m_engine->GeomPtrToRef(item));
    }
}

void ZLNKWHANDS::CalcAnimRemapNames()
{
    ZIKLNKOBJ::CalcAnimRemapNames();
    m_dropItem[0] = FindBestAnim("*Drop_Item_L*");
    m_dropItem[1] = FindBestAnim("*Drop_Item_R*");
    m_pickUp[0] = FindBestAnim("*Pick_Up*L*");
    m_pickUp[1] = FindBestAnim("*Pick_Up*R*");
    m_putGunA[0] = FindBestAnim("*Put_Gun_L*");
    m_putGunA[1] = FindBestAnim("*Put_Gun_R*");
    m_putGunB[0] = FindBestAnim("*Put_Gun_L*");
    m_putGunB[1] = FindBestAnim("*Put_Gun_R*");
    m_pullItem[0] = FindBestAnim("*Pull_Item_L*");
    m_pullItem[1] = FindBestAnim("*Pull_Item_R*");
    m_pullGun[0] = FindBestAnim("*Pull_Gun_L*");
    m_pullGun[1] = FindBestAnim("*Pull_Gun_R*");
    m_action[0] = FindBestAnim("P*_Bu*L*");
    m_action[1] = FindBestAnim("P*_Bu*R*");
    m_swapHands = FindBestAnim("*Swap_Hands");
    m_reload[ReloadAnim::LeftGun] = FindBestAnim("*reload_gun");
    m_reload[ReloadAnim::RightGun] = FindBestAnim("*reload_gun");
    m_reload[ReloadAnim::Rifle] = FindBestAnim("*reload_rifle");
    m_reload[ReloadAnim::Shotgun] = FindBestAnim("*reload_shotgun");
    m_reloadPumpgun = FindBestAnim("*reload_pumpgun");
    m_reloadRpg = FindBestAnim("*reload_rpg7");
    m_chamber[ReloadAnim::LeftGun] = FindBestAnim("*reload_gun");
    m_chamber[ReloadAnim::RightGun] = FindBestAnim("*reload_gun");
    m_chamber[ReloadAnim::Rifle] = FindBestAnim("*reload_rifle");
    m_chamber[ReloadAnim::Shotgun] = FindBestAnim("*reload_shotgun");
    m_chamber[ReloadAnim::Pumpgun] = FindBestAnim("*chamber_pumpgun");
    m_chamber[ReloadAnim::Rpg] = FindBestAnim("*reload_rpg7");
    m_getItem = FindBestAnim("UB_Get_Item");
    m_aimAnims[AimAnim::Rifle] = FindBestAnim("*Aim_Rifle");
    m_aimAnims[AimAnim::Two] = FindBestAnim("*Aim_Two*");
    m_aimAnims[AimAnim::Gun] = FindBestAnim("*Aim_Gun");
    m_aimAnims[AimAnim::Rpg] = FindBestAnim("UB_Aim_Rpg*");
    m_pointRight = FindBestAnim("*Point_Right");

    if (m_action[0])
        m_action[0]->Control &= ~AnimHeader::SyncPhase;
    if (m_action[1])
        m_action[1]->Control &= ~AnimHeader::SyncPhase;

    m_listen[0] = FindBestAnim("UB*Listen*01*");
    m_listen[1] = FindBestAnim("UB*Listen*02*");
    m_listen[2] = FindBestAnim("UB*Listen*03*");
    m_listen[3] = FindBestAnim("UB*Listen*04*");
    m_talk[0] = FindBestAnim("UB*Talk*01*");
    m_talk[1] = FindBestAnim("UB*Talk*02*");
    m_talk[2] = FindBestAnim("UB*Talk*03*");
    m_talk[3] = FindBestAnim("UB*Talk*04*");

    AnimHeader* talk = m_talk[0];
    AnimHeader* listen = m_listen[0];
    if (!talk)
        talk = listen;
    else if (!listen)
        listen = talk;
    if (!m_talk[0])
        m_talk[0] = talk;
    if (!m_talk[1])
        m_talk[1] = talk;
    if (!m_talk[2])
        m_talk[2] = talk;
    if (!m_talk[3])
        m_talk[3] = talk;
    if (!m_listen[0])
        m_listen[0] = listen;
    if (!m_listen[1])
        m_listen[1] = listen;
    if (!m_listen[2])
        m_listen[2] = listen;
    if (!m_listen[3])
        m_listen[3] = listen;
}

void ZLNKWHANDS::SetAimTarget(const float* position, float time, ZTARGET::CallBack callback)
{
    SetAimTarget(0, position, time, callback);
}

void ZLNKWHANDS::SetAimTarget(unsigned int geom, const float* position, float time, ZTARGET::CallBack callback)
{
    if (m_aimDisabled)
        return;

    ZGEOM* target;
    if (geom && (target = g_pSysInterface->m_engine->GeomRefToPtr(geom)))
    {
        vcpy(m_aimPosition, position);
        if (target->IsDerivedFrom(ZIKLNKOBJ::TypeID))
        {
            float matrix[9], center[3];
            static_cast<ZIKLNKOBJ*>(target)->GetRootCenter(matrix, center);
            vmmul(m_aimPosition, matrix);
            vadd(m_aimPosition, center);
        }
        else
            target->GetRootPoint(m_aimPosition);

        if (m_aim.Geom() != geom)
        {
            vset(m_targetVelocity, 0.0f, 0.0f, 0.0f);
            vcpy(m_aimTarget, m_aimPosition);
        }
    }
    else if (!m_aim.IsEnabled())
        vcpy(m_aimPosition, position);

    if (m_aim.IsEnabled() && !m_aim.Removing() && geom && m_aim.Geom() == geom)
    {
        m_flags &= ~AimFrozen;
        return;
    }

    m_flags &= ~AimFrozen;
    m_aim.SetMatPosGeom(0, position, geom);
    m_aim.SetCallBack(callback);
    if (!m_aim.IsEnabled() || m_aim.Removing())
        m_aim.SetTime(time, false);
    m_aim.Enable(true);
    ZItemWeapon* item = GetRHandWeapon();
    if (item)
        item->SetExtraPrecisionDegrees(m_extraPrecision);
}

void ZLNKWHANDS::FreezeAimTarget()
{
    if (m_aim.IsEnabled())
        m_flags |= AimFrozen;
}

void ZLNKWHANDS::DisableAim()
{
    RemoveAimTarget(0.0f, 0);
    m_aimDisabled = true;
}

void ZLNKWHANDS::EnableAim()
{
    m_aimDisabled = false;
}

bool ZLNKWHANDS::GetAimTarget(float* position)
{
    unsigned int geom = m_aim.Geom();
    if (geom && g_pSysInterface->m_engine->GeomRefToPtr(geom))
    {
        vcpy(position, m_aimTarget);
        return true;
    }
    float* pos = m_aim.Pos();
    if (pos)
    {
        vcpy(position, pos);
        GetRootPoint(position);
        return true;
    }
    return false;
}

void ZLNKWHANDS::SetWeaponPrecision(float degrees)
{
    m_extraPrecision = degrees;
    if (m_aim.IsEnabled())
    {
        ZItemWeapon* item = GetRHandWeapon();
        if (item)
            item->SetExtraPrecisionDegrees(degrees);
    }
}

const char* ZLNKWHANDS::GetAnimNameFromCollision(SIKBoneCollision* collision, bool big,
                                                  ZItemTemplateWeapon* info)
{
    int type = ZItemTemplateWeapon::Pistol;
    if (info)
        type = info->GetWeaponType();
    if (IsDerivedFrom(ZPlayer::TypeID))
        big = false;
    if (type == ZItemTemplateWeapon::Piano)
    {
        if (!striwcmp(objectName(info), "*Poison*"))
            return "Die_Poison";
        return "Die_Carrot";
    }
    if (type == ZItemTemplateWeapon::Knife && big)
        return "Die_Carrot";

    return HitAnimation(this, collision, big, false);
}

void ZLNKWHANDS::SetDialog(bool dialog)
{
    if (dialog)
        m_dialog = true;
    else
        m_dialog = false;
}

void ZLNKWHANDS::DialogListen(int index)
{
    if (index < 0)
        index = 0;
    else if (index > 3)
        index = 3;
    ActivateAnim(m_listen[index], ZBoneAnim::StartNow);
}

void ZLNKWHANDS::DialogTalk(int index)
{
    if (index < 0)
        index = 0;
    else if (index > 3)
        index = 3;
    ActivateAnim(m_talk[index], ZBoneAnim::StartNow | ZBoneAnim::Loop);
}

// The getter and setter use the same case order. Only the getter
// diagnoses invalid body parts.
#define DAMAGE_PARTS(op) \
    op(Face) op(LeftHand) op(RightHand) \
    op(LeftArm) op(RightArm) op(LeftLeg) op(RightLeg) \
    op(Torso) op(Head) op(Unassigned)

float ZLNKWHANDS::GetDamageMultForBone(unsigned char part) const
{
    switch (part)
    {
#define READ_PART(name) case BodyPart::name: return m_damageMult[DamageSlot::name];
        DAMAGE_PARTS(READ_PART)
#undef READ_PART
    default: ModuleDebugBreak();
    }
}

inline void ZLNKWHANDS::SetDamageMultForBone(unsigned char part, float value)
{
    switch (part)
    {
#define WRITE_PART(name) case BodyPart::name: m_damageMult[DamageSlot::name] = value; break;
        DAMAGE_PARTS(WRITE_PART)
#undef WRITE_PART
    }
}

#undef DAMAGE_PARTS

void ZLNKWHANDS::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    ZLNKOBJ::Draw(render, camera, matrix, position);
}
