#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsextend\\zlnkwhandsactions.cpp"

#include "engine/system/module_debug.h"
#include "zlnkwhandsactions.h"
#include "zlnkwhands_inline.h"
#include "engine/drawing/renderbase.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/system/sysinterface.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zplayer.h"

// Item-bearing actions share the same unsigned geometry reference format.
static inline void SaveActionItem(ZSaveGame& game, ZItem* const& item)
{
    game << g_pSysInterface->m_engine->GeomPtrToRef(item);
}

static inline ZItem* LoadActionItem(ZLoadGame& game)
{
    unsigned int ref;
    game >> ref;
    return static_cast<ZItem*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

ZActionGetItem::ZActionGetItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                               AnimHeader* first, AnimHeader* second)
    : ZLnkAction(id), m_item(0), m_owner(owner), m_hand(hand),
      m_first(first), m_second(second)
{
}

void ZActionGetItem::SetItem(ZItem* item)
{
    m_item = item;
}

void ZActionGetItem::Save(ZSaveGame& game)
{
    SaveActionItem(game, m_item);
}

void ZActionGetItem::Load(ZLoadGame& game)
{
    m_item = LoadActionItem(game);
}

bool ZActionGetItem::Execute()
{
    AnimHeader* anim = m_item->GetItemTemplate()->IsDerivedFrom(ZItemTemplateWeapon::TypeID)
        ? m_second : m_first;
    if (anim)
    {
        float speed = g_pSysInterface->FRand(REH2_SOURCE_FILE, 70) * 0.4f + 0.8f;
        m_owner->ActivateAnimSegment(anim, ZBoneAnim::StartNow, 0.0f, -1.0f, speed);
        m_hand->SetTarget(m_owner, 0, 0, 0.2f, &ZIKLNKOBJ::CallBackActionTarget);
        return true;
    }
    return CallBack();
}

bool ZActionGetItem::CallBack()
{
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_item);
    m_hand->m_target.Remove(m_owner, 0.0f, 0);
    m_hand->AttachItem(m_owner, ref);
    m_item->SetState(IS_SHOW, 0);
    m_item->SetState(IS_NORMAL, 0);
    return false;
}

ZActionPutItem::ZActionPutItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                               AnimHeader* first, AnimHeader* second)
    : ZLnkAction(id), m_owner(owner), m_hand(hand),
      m_first(first), m_second(second)
{
}

bool ZActionPutItem::Execute()
{
    ZItem* item = m_hand->GetItem();
    if (!item)
        return false;
    AnimHeader* anim = item->GetItemTemplate()->IsDerivedFrom(ZItemWeapon::TypeID)
        ? m_second : m_first;
    if (anim)
    {
        m_owner->ActivateAnim(anim, ZBoneAnim::StartNow);
        m_hand->SetTarget(m_owner, 0, 0, 0.5f, &ZIKLNKOBJ::CallBackActionTarget);
        return true;
    }
    return CallBack();
}

bool ZActionPutItem::CallBack()
{
    ZItem* item = m_hand->GetItem();
    g_pSysInterface->m_engine->GeomPtrToRef(item);
    if (item)
    {
        m_hand->m_target.Remove(m_owner, 0.0f, 0);
        m_hand->AttachItem(m_owner, 0);
        item->SetState(IS_HIDE, 0);
    }
    return false;
}

ZActionPickupItem::ZActionPickupItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                                     AnimHeader* anim, bool full)
    : ZLnkAction(id), m_item(0), m_owner(owner), m_hand(hand),
      m_full(full), m_anim(anim)
{
    m_previousOwner = 0;
}

void ZActionPickupItem::SetItem(ZItem* item)
{
    m_item = item;
}

void ZActionPickupItem::Save(ZSaveGame& game)
{
    SaveActionItem(game, m_item);
}

void ZActionPickupItem::Load(ZLoadGame& game)
{
    m_item = LoadActionItem(game);
}

bool ZActionPickupItem::Execute()
{
    float matrix[9], position[3];
    m_item->GetMainMatPos(matrix, position);
    ZGEOM* owner = m_item->GetItemOwner();
    if (owner && owner->IsDerivedFrom(ZLNKWHANDS::TypeID))
        owner->GetRootMatPos(matrix, position);
    else
        m_item->GetRootMatPos(matrix, position);
    m_owner->GetLocalMatPos(matrix, position);
    m_hand->SetTarget(m_owner, matrix, position, 0.84f, &ZIKLNKOBJ::CallBackActionTarget);

    if (m_full)
        m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 0.0f,
            (float)AnimFrameSpan(m_anim), 1.0f);
    else
    {
        float delta[3];
        m_owner->GetIKBonePos(m_owner->PelvisBoneIndex(), delta);
        vsub(delta, position);
        if (delta[1] > 80.0f)
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 0.0f, 31.0f, 1.0f);
        else if (delta[1] > 50.0f)
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 46.0f, 76.0f, 1.0f);
        else if (delta[1] > 20.0f)
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 91.0f, 121.0f, 1.0f);
        else if (delta[1] > -60.0f)
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 136.0f, 166.0f, 1.0f);
        else
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 181.0f, 228.0f, 1.0f);
    }
    m_previousOwner = m_item->GetItemOwner();
    return true;
}

bool ZActionPickupItem::CallBack()
{
    if (m_item->GetItemOwner() == m_previousOwner)
    {
        m_item->FreeEvent("QRigidBody");
        m_hand->m_target.Remove(m_owner, 0.3f, 0);
        if (m_item->IsDerivedFrom(ZItemAmmo::TypeID))
        {
            m_item->SetState(IS_HIDE, 0);
            m_item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(m_owner), 0, true);
        }
        else
        {
            unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_item);
            m_hand->AttachItem(m_owner, ref);
            m_item->SetState(IS_NORMAL, 0);
        }
    }
    return false;
}

ZActionDropItem::ZActionDropItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand, AnimHeader* anim)
    : ZLnkAction(id), m_owner(owner), m_hand(hand), m_anim(anim)
{
}

bool ZActionDropItem::Execute()
{
    if (!m_hand->GetItem())
        return false;
    m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 0.0f, 10.0f, 1.0f);
    m_hand->SetTarget(m_owner, 0, 0, 0.4f, &ZIKLNKOBJ::CallBackActionTarget);
    return true;
}

bool ZActionDropItem::CallBack()
{
    ZItem* item = m_hand->GetItem();
    if (item)
    {
        m_hand->m_target.Remove(m_owner, 0.0f, 0);
        m_hand->AttachItem(m_owner, 0);
        item->SetState(IS_NORMAL, 0);
        m_owner->PerformDrop(item);
    }
    return false;
}

ZActionSwapItems::ZActionSwapItems(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* first,
                                   ZIKHAND* second, AnimHeader* anim)
    : ZLnkAction(id), m_owner(owner), m_first(first), m_second(second), m_anim(anim)
{
}

bool ZActionSwapItems::Execute()
{
    m_owner->ActivateAnim(m_anim, ZBoneAnim::StartNow);
    m_first->SetTarget(m_owner, 0, 0, 0.5f, &ZIKLNKOBJ::CallBackActionTarget);
    return true;
}

bool ZActionSwapItems::CallBack()
{
    m_first->m_target.Remove(m_owner, 0.0f, 0);
    m_second->m_target.Remove(m_owner, 0.0f, 0);
    ZItem* first = m_first->GetItem();
    m_first->AttachItem(m_owner, 0);
    ZItem* second = m_second->GetItem();
    m_second->AttachItem(m_owner, 0);
    if (first)
        m_second->AttachItem(m_owner, g_pSysInterface->m_engine->GeomPtrToRef(first));
    if (second)
        m_first->AttachItem(m_owner, g_pSysInterface->m_engine->GeomPtrToRef(second));
    return false;
}

ZActionPushButton::ZActionPushButton(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand, AnimHeader* anim)
    : ZLnkAction(id), m_item(0), m_owner(owner), m_hand(hand), m_anim(anim)
{
}

void ZActionPushButton::SetItem(ZItem* item)
{
    m_item = item;
}

void ZActionPushButton::Save(ZSaveGame& game)
{
    SaveActionItem(game, m_item);
}

void ZActionPushButton::Load(ZLoadGame& game)
{
    m_item = LoadActionItem(game);
}

bool ZActionPushButton::Execute()
{
    float matrix[9], position[3], center[9], origin[3], delta[3];
    m_item->GetRootTM(matrix, position);
    m_owner->GetRootCenter(center, origin);
    vsub(delta, position, origin);
    vmtmul(delta, center);
    m_owner->GetLocalPoint(position);
    m_hand->SetTarget(m_owner, 0, position, 0.8f, &ZIKLNKOBJ::CallBackActionTarget);

    if (fast_fabs(delta[0]) < fast_fabs(delta[2]))
    {
        if (fast_fabs(matrix[4]) > fast_fabs(matrix[1]))
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 90.0f, 119.0f, 1.0f);
        else
            m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 30.0f, 59.0f, 1.0f);
    }
    else if (delta[0] < 0.0f)
        m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 0.0f, 29.0f, 1.0f);
    else
        m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 60.0f, 89.0f, 1.0f);
    return true;
}

bool ZActionPushButton::CallBack()
{
    m_item->SetState(IS_ACTIVATE, 0);
    m_hand->m_target.Remove(m_owner, 0.3f, 0);
    return false;
}

ZActionReloadItem::ZActionReloadItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                                     AnimHeader* gun, AnimHeader* rifle, AnimHeader* shotgun,
                                     AnimHeader* pumpgun, AnimHeader* rpg)
    : ZLnkAction(id), m_owner(owner), m_hand(hand),
      m_gun(gun), m_rifle(rifle), m_pumpgun(pumpgun),
      m_shotgun(shotgun), m_rpg(rpg), m_selected(0)
{
}

void ZActionReloadItem::Save(ZSaveGame& game)
{
    game << m_start;
    if (m_selected)
    {
        game << true;
        game << GetReloadAnimId(m_selected);
    }
    else
        game << false;
}

void ZActionReloadItem::Load(ZLoadGame& game)
{
    game >> m_start;
    bool selected;
    game >> selected;
    if (selected)
    {
        unsigned int id;
        game >> id;
        m_selected = GetReloadAnimFromId(id);
    }
}

unsigned int ZActionReloadItem::GetReloadAnimId(AnimHeader* anim)
{
    if (anim == m_gun)
        return 1;
    if (anim == m_rifle)
        return 2;
    if (anim == m_shotgun)
        return 3;
    if (anim == m_pumpgun)
        return 4;
    if (anim == m_rpg)
        return 5;
    ModuleDebugBreak();
}

AnimHeader* ZActionReloadItem::GetReloadAnimFromId(unsigned int id)
{
    switch (id)
    {
    case 1: return m_gun;
    case 2: return m_rifle;
    case 3: return m_shotgun;
    case 4: return m_pumpgun;
    case 5: return m_rpg;
    default: ModuleDebugBreak();
    }
}

AnimHeader* ZActionReloadItem::GetReloadAnim(ZItemTemplateWeapon* info)
{
    AnimHeader* anim;
    switch (info->GetWeaponType())
    {
    case ZItemTemplateWeapon::Pistol:
    case ZItemTemplateWeapon::Revolver:
    case ZItemTemplateWeapon::SubMachineGun:
        return m_gun;
    case ZItemTemplateWeapon::MachineGun:
    case ZItemTemplateWeapon::Rifle:
        anim = m_rifle;
        break;
    case ZItemTemplateWeapon::ShotGun:
        anim = m_shotgun;
        break;
    case ZItemTemplateWeapon::PumpGun:
        anim = m_pumpgun;
        break;
    case ZItemTemplateWeapon::RocketLauncher:
        anim = m_rpg;
        break;
    default:
        return m_gun;
    }
    return anim ? anim : m_gun;
}

static inline void BlendItemFrame(ZLNKWHANDS* const& owner, AnimHeader* anim, float fraction)
{
    owner->SetBoneFrameBlend(anim, fraction,
        anim->GetBlendTime(), false, BoneFrame::Override);
    owner->SetAimInPosition(false);
}

static inline float ItemAnimFraction(AnimHeader* anim, const TIMETYPE& now, const TIMETYPE& start)
{
    int frames = AnimFrameSpan(anim);
    float fraction = 0.0f;
    if (frames)
        fraction = ((now - start).secs * (1.0f / 1024.0f)) / (frames * 0.04f);
    return fraction;
}

static inline bool HandAnimationPaused()
{
    if (g_pSysInterface && g_pSysInterface->m_currentRender)
        return g_pSysInterface->m_currentRender->m_cutSequenceCount != 0;
    return false;
}

void ZActionReloadItem::ReloadWeapon(ZItemWeapon* item)
{
    int available = m_owner->GetAmmoFor(item);
    int capacity = item->GetProjectilesPerMagazine();
    int current = item->GetProjectilesInMagazine();
    int count = ReloadTransfer(capacity, available, current);
    if (m_owner->IsDerivedFrom(ZPlayer::TypeID))
        m_owner->SetAmmoFor(item, available - count);
    item->SetProjectilesInMagazine(current + count);
    item->SetBulletInChamber(true);
    item->SetState(IS_NORMAL, 0);
    m_owner->SendCommand(REH2_REGISTER_MESSAGE("ReloadDone", 680), 0, 0);
}

bool ZActionReloadItem::Execute()
{
    static const float fReloadDelay = 0.3f;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(m_hand->GetItem());
    item->SetState(IS_NORMAL, 0);
    m_start = g_pSysInterface->m_frameTime - TIMETYPE::FromSeconds(-fReloadDelay);
    m_selected = GetReloadAnim(item->GetWeaponTemplate());
    return true;
}

bool ZActionReloadItem::Update()
{
    if (HandAnimationPaused())
        return true;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(m_hand->GetItem());
    if (item)
    {
        if (!m_selected)
        {
            item->SetState(IS_EXTRA1, 0);
            ReloadWeapon(item);
            return false;
        }
        TIMETYPE now = g_pSysInterface->m_frameTime;
        if (now.secs < m_start.secs)
            return true;
        item->SetState(IS_EXTRA1, 0);
        float fraction = ItemAnimFraction(m_selected, now, m_start);
        if (fraction > 1.0f)
        {
            ReloadWeapon(item);
            return false;
        }
        BlendItemFrame(m_owner, m_selected, fraction);
        return true;
    }
    return false;
}

ZActionChamberItem::ZActionChamberItem(unsigned int id, ZLNKWHANDS* owner, ZIKHAND* hand,
                                       AnimHeader* gun, AnimHeader* rifle, AnimHeader* shotgun,
                                       AnimHeader* pumpgun, AnimHeader* rpg, AnimHeader* grenade)
    : ZLnkAction(id), m_owner(owner), m_hand(hand),
      m_gun(gun), m_rifle(rifle), m_pumpgun(pumpgun),
      m_shotgun(shotgun), m_rpg(rpg), m_grenade(grenade), m_selected(0)
{
}

void ZActionChamberItem::Save(ZSaveGame& game)
{
    game << m_start;
    if (m_selected)
    {
        game << true;
        unsigned int id;
        if (m_selected == m_gun)
            id = 1;
        else if (m_selected == m_rifle)
            id = 2;
        else if (m_selected == m_shotgun)
            id = 3;
        else if (m_selected == m_pumpgun)
            id = 4;
        else if (m_selected == m_rpg)
            id = 5;
        else if (m_selected == m_grenade)
            id = 6;
        else
            ModuleDebugBreak();
        game << id;
    }
    else
        game << false;
}

void ZActionChamberItem::Load(ZLoadGame& game)
{
    game >> m_start;
    bool selected;
    game >> selected;
    if (selected)
    {
        unsigned int id;
        game >> id;
        switch (id)
        {
        case 1: m_selected = m_gun; break;
        case 2: m_selected = m_rifle; break;
        case 3: m_selected = m_shotgun; break;
        case 4: m_selected = m_pumpgun; break;
        case 5: m_selected = m_rpg; break;
        case 6: m_selected = m_grenade; break;
        default: ModuleDebugBreak();
        }
    }
}

AnimHeader* ZActionChamberItem::GetChamberAnim(ZItemTemplateWeapon* info)
{
    switch (info->GetWeaponType())
    {
    case ZItemTemplateWeapon::Pistol:
    case ZItemTemplateWeapon::Revolver:
    case ZItemTemplateWeapon::SubMachineGun:
        return m_gun;
    case ZItemTemplateWeapon::MachineGun:
    case ZItemTemplateWeapon::Rifle:
        return m_rifle;
    case ZItemTemplateWeapon::ShotGun:
        return m_shotgun;
    case ZItemTemplateWeapon::PumpGun:
        return m_pumpgun;
    case ZItemTemplateWeapon::RocketLauncher:
        return m_rpg;
    case ZItemTemplateWeapon::Grenade:
        return m_grenade;
    default:
        return m_gun;
    }
}

void ZActionChamberItem::ChamberWeapon(ZItemWeapon* item)
{
    item->GetAmmoTemplate();
    item->SetBulletInChamber(true);
    item->SetState(IS_NORMAL, 0);
    m_owner->SendCommand(REH2_REGISTER_MESSAGE("ChamberDone", 921), 0, 0);
}

bool ZActionChamberItem::Execute()
{
    static const float fChamberDelay = 0.3f;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(m_hand->GetItem());
    m_start = g_pSysInterface->m_frameTime - TIMETYPE::FromSeconds(-fChamberDelay);
    m_selected = GetChamberAnim(item->GetWeaponTemplate());
    return true;
}

bool ZActionChamberItem::Update()
{
    if (HandAnimationPaused())
        return true;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(m_hand->GetItem());
    if (item)
    {
        if (!m_selected)
        {
            item->SetState(IS_EXTRA2, 0);
            ChamberWeapon(item);
            return false;
        }
        TIMETYPE now = g_pSysInterface->m_frameTime;
        if (now.secs < m_start.secs)
            return true;
        item->SetState(IS_EXTRA2, 0);
        float fraction = ItemAnimFraction(m_selected, now, m_start);
        if (fraction > 1.0f)
        {
            ChamberWeapon(item);
            return false;
        }
        BlendItemFrame(m_owner, m_selected, fraction);
        return true;
    }
    return false;
}
