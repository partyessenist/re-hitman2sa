#define REH2_ZSTL_LAYERED_DESTROY
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\tracklnk_hm2.cpp"

#include "hitman2/characters/tracklnk_hm2.h"
#include "hitman2/characters/difficulty.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/dynamics/ragdollparticle.h"
#include "hitman2/characters/waypointrouts.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zprojectmarks.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/geomsbase/zboneparticle.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "hitman2/characters/zhitman2actions.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/eventsbase/cuiaction.h"
#include "engine/eventsbase/inventory.h"
#include "engine/eventsbase/zattachgeomtobone.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zlnkwhands_inline.h"
#include "engine/geomsextend/hitinfo.h"
#include "hitman2/characters/damage.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/zbonemodifybase.h"
#include "engine/geomsextend/zactor_sound.h"
#include "engine/system/module_debug.h"
#include "hitman2/characters/zhitman2.h"
#include "engine/geomsextend/zplayer_inline.h"
#include "engine/classinfo.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include <string.h>
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/geomsbase/zgroup.h"
#include "hitman2/namedlist_inline.h"
#include "statequeue_inline.h"

// SLUS calls the global long overload in elevator.cpp. This Windows
// copy folds with the local int helper in C4_1LaundryChute.cpp.
static unsigned int __fastcall AddCUIAction(ZGEOM* geom, const char* name, const char* text, long type,
                                   unsigned short message, unsigned int ref, long priority, long value)
{
    return CreateCUIAction(geom, name, text, type, message, ref, priority, value);
}

static void __fastcall RemoveCUIAction(ZGEOM* geom, const char* name)
{
    RemoveNamedCUIAction(geom, name, REH2_SOURCE_FILE, 58);
}

__declspec(dllexport) ZGEOMCLASSINFO ZTRACKLNKHM2_ClassInfo("ZTRACKLNKHM2", sizeof(ZTRACKLNKHM2), "ZActor",
    ZTRACKLNKHM2::TypeID, 0, 0, ZGEOMAllocator<ZTRACKLNKHM2>::AllocOne);

bool ZTRACKLNKHM2::s_bLethalChargeHit;
bool ZTRACKLNKHM2::s_bHitmanIsAli;
bool ZTRACKLNKHM2::s_bHM2Bomb;

ZTRACKLNKHM2::ZTRACKLNKHM2(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZActor(info, name, base)
{
    m_dragParticle = 0;
    m_dragger = 0;
    m_takeClothes = REH2_REGISTER_MESSAGE("MSG_CHANGECLOTHES", 83);
    m_changedClothes = REH2_REGISTER_MESSAGE("Hitman_ChangedClothes", 84);
    m_changeNude = REH2_REGISTER_MESSAGE("MSG_ChangeNude", 85);
    m_damage = REH2_REGISTER_MESSAGE("MSG_DAMAGE", 86);
    m_scriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 87);
    m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 88);
    m_dragStart = REH2_REGISTER_MESSAGE("MSG_DRAGSTART", 89);
    m_dragEnd = REH2_REGISTER_MESSAGE("MSG_DRAGEND", 90);
    m_changeMesh = REH2_REGISTER_MESSAGE("MSG_ChangeMesh", 91);
    m_hitObject = REH2_REGISTER_MESSAGE("HitObject", 92);

    m_useScriptUBAnim = false;
    m_bloodChecked = false;
    m_originalDress = 0;
    m_blood = &m_bloodEntity;
    m_lockUBAnim = true;
    m_baseForce = 1.0f;
    s_bLethalChargeHit = false;
    s_bHitmanIsAli = false;
    m_autoAimTarget = true;
    m_frozen = false;
    m_allowDisable = true;
    m_bodyReported = false;
    m_bodyUnconscious = false;
    m_weaponCreated = false;
    m_damageMult[DamageSlot::LeftArm] = 3.0f;
    m_damageMult[DamageSlot::RightArm] = 3.0f;
    m_deathTrack = 0;
    m_damageMult[DamageSlot::Head] = 100.0f;
}

ZTRACKLNKHM2::~ZTRACKLNKHM2()
{
    if (m_originalDress)
        delete[] m_originalDress;
}

static inline void ReadOutfitRef(DBLK* block, REF& ref)
{
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&ref, 1);
}

static inline void CheckOutfitGroup(ZTRACKLNKHM2* actor, ZGEOM* group)
{
    // Earlier Windows prints the actor name in two distinct warnings for
    // HitmanAs and NudeGeom (lines 119 and 122). The pair check came later.
    if (group && !group->IsDerivedFrom(ZGROUP::TypeID))
        static_cast<char*>(actor->CalcTotalName(true));
}

void ZTRACKLNKHM2::CopyDataBlock(DBLK* block)
{
    ZActor::CopyDataBlock(block);
    m_hitmanAs = 0;
    m_nude = 0;
    m_originalDress = new char[strlen(m_meshName) + 1];
    strcpy(m_originalDress, m_meshName);
    ReadOutfitRef(block, m_hitmanAs);
    ReadOutfitRef(block, m_nude);

    ZGEOM* first = g_pSysInterface->m_engine->GeomRefToPtr(m_hitmanAs);
    CheckOutfitGroup(this, first);
    ZGEOM* second = g_pSysInterface->m_engine->GeomRefToPtr(m_nude);
    CheckOutfitGroup(this, second);
    if ((first && !second) || (!first && second))
        CalcTotalName(true);
    block->NextBlock();
}

void ZTRACKLNKHM2::ClassInit()
{
    ZActor::ClassInit();
    if (!m_inventoryList)
        m_inventoryList = static_cast<CInventory*>(AddEventRunTime("ZGEOM_Inventory", 0));
    m_wearingClothes = true;
    m_takeClothesAction = false;
    m_dragEnabled = false;
    m_pickupClothes = false;
}

void ZTRACKLNKHM2::ClassInit2()
{
    ZActor::ClassInit2();
    ZGEOM* actors = g_pSysInterface->m_engine->GeomRefToPtr(GetActorList());
    unsigned int refs[2];
    refs[0] = g_pSysInterface->m_engine->GeomPtrToRef(this);
    refs[1] = ReadSceneCom("HitmanGround");
    if (refs[1])
        SendCommand(actors, REH2_REGISTER_MESSAGE("Msg_SeerObjectAdd", 223), refs);

    switch (Difficulty::Get())
    {
    case Difficulty::Easy:
        SetWeaponPrecision(3.0f);
        break;
    case Difficulty::Medium:
        SetWeaponPrecision(2.0f);
        break;
    case Difficulty::Hard:
        SetWeaponPrecision(1.0f);
        break;
    default:
        SetWeaponPrecision(1.5f);
        break;
    }
}

void ZTRACKLNKHM2::ClassFrameUpdate()
{
    if (m_frozen)
        return;

    if (m_dragger)
    {
        ZIKLNKOBJ* dragger = static_cast<ZIKLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_dragger));
        if (dragger)
        {
            float point[3];
            if (m_dragBone >= 0)
                dragger->GetIKBonePos(m_dragBone, point);
            else
                point[0] = point[1] = point[2] = 0.0f;
            // Both the bone and fallback paths pass the result through GetRootPoint.
            dragger->GetRootPoint(point);
            if (ActivateRagdoll(true, false, true))
            {
                int particles[] = {RagdollParticle::RightWrist, RagdollParticle::LeftWrist,
                    RagdollParticle::RightAnkle, RagdollParticle::LeftAnkle};
                if (!m_dragParticle)
                {
                    float best = 1000000.0f;
                    int particle = 0;
                    for (int i = 0; i < 4; ++i)
                    {
                        float pos[3];
                        if (m_boneModifier->GetParticlePos(pos, particles[i]))
                        {
                            float distance = vdist(pos, point);
                            if (distance < best)
                            {
                                best = distance;
                                particle = particles[i];
                            }
                        }
                    }
                    m_dragParticle = particle;
                }
                if (!m_dragParticle || !m_boneModifier->FixParticle(m_dragParticle, point))
                {
                    EndDrag();
                    unsigned int player = ReadSceneCom("HitmanGround");
                    static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(player))->DragBody(0);
                }
            }
        }
        else
            EndDrag();
    }

    if (m_pickupClothes && GetActorState() == Inactive && !m_boneModifier->IsRagdollActive())
    {
        m_pickupClothes = false;
        EnablePickupClothes();
    }

    if (GetActorState() != Inactive)
    {
        ZItemWeapon* weapon = GetRHandWeapon();
        if (weapon && weapon->GetWeaponTemplate()->CanHaveMagazines())
        {
            if (!weapon->GetProjectilesInMagazine())
                Reload(weapon);
            else if (!weapon->GetBulletInChamber())
                Chamber(weapon);
        }
    }
    else if (!m_bloodChecked)
    {
        ZBloodStains* stains = ReadSceneGeom<ZBloodStains>("rBloodStains");
        if (stains && !m_boneModifier->IsRagdollActive())
        {
            COLI hit;
            hit.lp[0] = hit.lp[1] = hit.lp[2] = 0.0f;
            GetRootPoint(hit.lp);
            hit.lp[1] += 100.0f;
            hit.ln[0] = 0.0f;
            hit.ln[1] = -200.0f;
            hit.ln[2] = 0.0f;
            if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &hit, GT_StdObjs, GeomCollision::Background, -1, true, false))
                stains->CreateBloodStain(&hit, 0, 80.0f);
            m_bloodChecked = true;
        }
    }
    ZActor::ClassFrameUpdate();
}

inline void ActorFuzzyState::Save(ZSaveGame* game)
{
    *game << m_turnTime;
    *game << m_angerTime;
    *game << m_responseTime;
    *game << m_checkUntil;
    *game << m_alertTime;
    *game << m_lastSeenTime;
    *game << m_mode;
    *game << m_multiplier;
}

inline void ActorFuzzyState::Load(ZLoadGame* game)
{
    *game >> m_turnTime;
    *game >> m_angerTime;
    *game >> m_responseTime;
    *game >> m_checkUntil;
    *game >> m_alertTime;
    *game >> m_lastSeenTime;
    *game >> m_mode;
    *game >> m_multiplier;
}

bool ZTRACKLNKHM2::Save(ZSaveGame* game)
{
    ZActor::Save(game);
    *game << m_weapon;
    *game << m_weaponTemplate;
    *game << m_dragger;
    *game << m_dragBone;
    *game << m_dragParticle;
    *game << m_baseForce;
    game->Add(m_flags, sizeof(m_flags));
    game->AddSafePointer(m_scriptUBAnim);
    m_goals.Save(*game);
    m_fuzzy.Save(game);
    return true;
}

bool ZTRACKLNKHM2::Load(ZLoadGame* game)
{
    ZActor::Load(game);
    *game >> m_weapon;
    *game >> m_weaponTemplate;
    *game >> m_dragger;
    *game >> m_dragBone;
    *game >> m_dragParticle;
    *game >> m_baseForce;
    game->Get(m_flags, sizeof(m_flags));
    m_scriptUBAnim = static_cast<AnimHeader*>(game->GetSafePointer());
    m_goals.Load(*game);
    m_fuzzy.Load(game);
    return true;
}

void ZTRACKLNKHM2::Draw(ZRender* render, ZCAMERA* camera, const float* p, const float* d)
{
    ZActor::Draw(render, camera, p, d);
}

int ZTRACKLNKHM2::ClassCommand(unsigned short command, void* data)
{
    if (command == m_changeNude)
    {
        ZGROUP* nude = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_nude));
        if (nude)
        {
            ChangeMesh(nude);
            RemoveCUIAction(this,
                g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "TakeClothes"));
            ZAttachGeomToBone* attachment = static_cast<ZAttachGeomToBone*>(FindEvent("AttachGeomToBone"));
            if (attachment)
            {
                unsigned int ref = attachment->m_object;
                ZGEOM* eyes = g_pSysInterface->m_engine->GeomRefToPtr(ref);
                if (!stricmp(objectName(eyes), "Ninja_Eyes01"))
                    attachment->Detach();
            }
            m_wearingClothes = false;
        }
        if (g_pSysInterface->m_sound)
            SetShoeMaterial(g_pSysInterface->m_sound->FindMaterial("Barefoot"));
    }
    if (command == m_changeMesh)
    {
        if (data)
            ChangeMesh(static_cast<ZGROUP*>(data));
        return 0;
    }
    if (command == m_dragStart)
    {
        StartDrag(reinterpret_cast<unsigned int>(data));
        return 0;
    }
    if (command == m_dragEnd)
    {
        EndDrag();
        return 0;
    }
    if (command == m_changedClothes)
    {
        OnHitmanChangedClothes();
        return 0;
    }
    if (command == m_projectileHit)
    {
        OnDamage(static_cast<SHitInfo*>(data));
        return 0;
    }
    if (command == m_damage)
    {
        OnDamage(static_cast<ZHM2Damage*>(data));
        return 0;
    }
    if (command == m_hitObject)
    {
        OnHitObject(static_cast<COLI*>(data));
        return 0;
    }
    if (command == m_animEndMessage && m_deathTrack)
    {
        int id;
        static_cast<CSharedCom*>(data)->GetVal("lAnimID", &id);
        if (m_deathTrack->m_animID == id)
            m_deathTrack = 0;
    }
    ZActor::ClassCommand(command, data);
    return 0;
}

AnimHeader* ZTRACKLNKHM2::GetCurrentUBAnim() const
{
    if (m_lockUBAnim)
    {
        if (m_useScriptUBAnim)
            return m_scriptUBAnim;
        ZItem* item = GetRHandItem();
        if (item)
        {
            ZItemTemplate* info = item->GetItemTemplate();
            if (!stricmp(objectName(info), "ChocolateBox"))
                return m_carryTray;
            if (!stricmp(objectName(info), "Pizza"))
                return m_holdPizza;
        }
        return ZActor::GetCurrentUBAnim();
    }
    return 0;
}

void ZTRACKLNKHM2::OnSound(REFTAB* sounds)
{
    ActorSoundMessage message;

    if (!sounds)
        return;
    RefRun it;
    sounds->RunInitNxtRef(&it);
    CEVENTCONTROLLER::Notification* sound;
    while ((sound = reinterpret_cast<CEVENTCONTROLLER::Notification*>(sounds->RunNxtRefPtr(&it))) != 0)
    {
        const char* name;
        ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(sound->source);
        if (source == this)
            ModuleDebugBreak();
        switch (sound->type)
        {
        case SoundEvent::Shot:
            name = "Msg_Sound_Shot";
            break;
        case SoundEvent::Empty:
            name = "Msg_Sound_Empty";
            break;
        case SoundEvent::Die:
            name = "Msg_Sound_Die";
            break;
        case SoundEvent::Pain:
            name = "Msg_Sound_Pain";
            break;
        case SoundEvent::FootStep:
        {
            name = "Msg_Sound_FootStep";
            float range = 500.0f;
            ZGEOM* player = g_pSysInterface->m_engine->GeomRefToPtr(sound->source);
            if (player && player->IsDerivedFrom(ZHITMAN2::TypeID) && static_cast<ZHITMAN2*>(player)->IsRunning())
                range = 1000.0f;
            if (range < sound->distance)
                continue;
            if (SuppressesFootsteps(source))
                continue;
            break;
        }
        case SoundEvent::Door:
        {
            ZGEOM* player = g_pSysInterface->m_engine->GeomRefToPtr(sound->source);
            if (player && player->IsDerivedFrom(ZHITMAN2::TypeID) && static_cast<ZHITMAN2*>(player)->IsSneaking())
                continue;
            name = "Msg_Sound_Door";
            if (sound->distance > 1000.0f)
                continue;
            break;
        }
        case SoundEvent::Impact:
            name = "Msg_Sound_Impact";
            if (sound->distance > 1500.0f)
                continue;
            break;
        case SoundEvent::Strangulated:
            name = "Msg_Sound_Strangulated";
            if (sound->distance > 700.0f)
                continue;
            break;
        case SoundEvent::SilentShotLongRange:
            name = "Msg_Sound_SilentShot";
            if (sound->distance > 1500.0f)
                continue;
            break;
        case SoundEvent::SilentShot:
        case SoundEvent::SilentShot10:
            name = "Msg_Sound_SilentShot";
            if (sound->distance > 700.0f)
                continue;
            break;
        default:
            return;
        }
        message.Set(sound);
        unsigned short command = REH2_REGISTER_MESSAGE(name, 676);
        ScriptCommand(command, &message);
    }
}

void ZTRACKLNKHM2::PostDie()
{
}

REF ZTRACKLNKHM2::CreateWeapon()
{
    if (!m_weaponCreated)
    {
        ZItem* item = CreateItemFromItemTemplate(GetWeaponTemplate());
        m_weapon = g_pSysInterface->m_engine->GeomPtrToRef(item);
        m_weaponCreated = true;
        if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
            ZItemTemplateWeapon* info = weapon->GetWeaponTemplate();
            ZItemTemplateAmmo* ammo = weapon->GetAmmoTemplate();
            weapon->GetProjectilesInMagazine();
            weapon->GetBulletInChamber();
            if (ammo && info && info->CanFireProjectiles())
            {
                int count = weapon->GetProjectilesPerMagazine();
                weapon->SetProjectilesInMagazine(count);
                weapon->SetBulletInChamber(true);
            }
        }
    }
    return m_weapon;
}

void ZTRACKLNKHM2::ResetWeapon()
{
    m_weapon = 0;
    m_weaponCreated = false;
}

REF ZTRACKLNKHM2::GetWeapon() const
{
    return m_weapon;
}

void ZTRACKLNKHM2::SetWeaponTemplate(REF ref)
{
    m_weaponTemplate = ref;
}

REF ZTRACKLNKHM2::GetWeaponTemplate() const
{
    return m_weaponTemplate;
}

ZItemTemplate* ZTRACKLNKHM2::GetItemTemplate(REF ref)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!geom)
        return 0;
    return geom->IsDerivedFrom(ZItemTemplate::TypeID) ? static_cast<ZItemTemplate*>(geom) : 0;
}

ZItem* ZTRACKLNKHM2::CreateItemFromItemTemplate(REF ref)
{
    if (!FindEvent("Inventory"))
    {
        ZEventBase* event = AddEventRunTime("ZGEOM_Inventory", -1);
        event->Call(EventType::Init, 0, 0);
        event->m_flags |= EventFlag::InitCalled;
        event->Call(EventType::Init2, 0, 0);
    }
    ZItemTemplate* info = GetItemTemplate(ref);
    if (!info)
        return 0;
    ZItem* item = info->CreateItem(g_pSysInterface->m_engine->m_pRoot);
    item->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(this),
        static_cast<ZGROUP*>(Parent()), true);
    return item;
}

bool ZTRACKLNKHM2::ActivateItem(REF ref)
{
    if (!g_pSysInterface->m_engine->GeomRefToPtr(ref))
        return false;
    if (!CheckActionQueue(HandAction::GetRight))
        AddAction(HandAction::GetRight, ref);
    return true;
}

bool ZTRACKLNKHM2::ConcealItem(REF ref)
{
    ZItem* item = REH2_RESOLVE_ITEM(ref);
    if (!item)
        return false;
    if (item != GetRHandItem())
    {
        item->GetItemTemplate();
        Parent();
        return false;
    }
    if (!CheckActionQueue(HandAction::PutRight))
        AddAction(HandAction::PutRight, 0);
    return true;
}

int ZTRACKLNKHM2::GetAmmoFor(ZItemWeapon*)
{
    return 999;
}

void ZTRACKLNKHM2::FireWeapon(REF ref, float time)
{
    if ((unsigned int)ReadSceneCom("HitmanDisabled"))
        return;
    ZItem* item = REH2_RESOLVE_ITEM(ref);
    if (item)
    {
        FireShotNotify();
        item->SetState(IS_ACTIVATE, 0);
        if (time == 0.0f)
            item->SetState(IS_NORMAL, 0);
    }
}

void ZTRACKLNKHM2::OnHitmanChangedClothes()
{
}

void ZTRACKLNKHM2::Die()
{
    ZItem* item = REH2_RESOLVE_ITEM(m_weapon);
    m_bodyReported = false;
    RemoveAllActions();
    if (m_weaponTemplate && !m_weapon)
    {
        m_weapon = CreateWeapon();
        item = REH2_RESOLVE_ITEM(m_weapon);
        if (item)
            item->SetState(IS_HIDE, 0);
    }
    if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
        weapon->SetProjectilesInMagazine(weapon->GetProjectilesPerMagazine());
        weapon->SetBulletInChamber(true);
    }
    PostDie();
    ZActor::Die();
    SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(GetActorList()),
        REH2_REGISTER_MESSAGE("Msg_SeerDel", 911),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(this));
    SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(GetActorList()),
        REH2_REGISTER_MESSAGE("Msg_ObjectAdd", 914),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(this));
    m_pickupClothes = true;
    EnableDrag(false);
    CancelPathOnDeath();
    ActivateRagdollOrAnim();
}

void ZTRACKLNKHM2::ActivateRagdollOrAnim()
{
    if (m_deathTrack)
        return;
    if (!ActivateRagdoll(true, true, false))
    {
        AnimHeader* anim = g_pSysInterface->FRand(REH2_SOURCE_FILE, 932) > 0.5f
            ? m_dieForward : m_dieBackward;
        StopAllAnims();
        m_deathTrack = ActivateAnim(anim, ZBoneAnim::StartNow);
    }
    CreateWeapon();
    SendCommand(REH2_REGISTER_MESSAGE("InventoryOwnerDied", 945), 0, 0);
}

void ZTRACKLNKHM2::DieByForce(const float* point, const float* direction, float force, unsigned int id)
{
    if (GetActorState() == Inactive)
        return;
    force = force < 1.0f ? force : 1.0f;
    ZActor::DieByForce(point, direction, force, id);
    SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(GetActorList()),
        REH2_REGISTER_MESSAGE("Msg_SeerDel", 964),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(this));
    ZItem* item = GetRHandItem();
    if (item)
    {
        ZLNKWHANDS::SlipRHandItem();
        PerformDrop(item);
        if (item->IsDerivedFrom(ZItemWeapon::TypeID))
            static_cast<ZItemWeapon*>(item)->SetProjectilesInMagazine(
                (int)(g_pSysInterface->FRand(REH2_SOURCE_FILE, 978) * 20.0f));
    }
    item = GetLHandItem();
    if (item)
    {
        ZLNKWHANDS::SlipLHandItem();
        PerformDrop(item);
        if (item->IsDerivedFrom(ZItemWeapon::TypeID))
            static_cast<ZItemWeapon*>(item)->SetProjectilesInMagazine(
                (int)(g_pSysInterface->FRand(REH2_SOURCE_FILE, 989) * 20.0f));
    }
    m_weapon = 0;
    ActivateRagdollOrAnim();
}

void ZTRACKLNKHM2::EnablePickupClothes()
{
    if (m_wearingClothes && !m_takeClothesAction)
    {
        if (g_pSysInterface->m_engine->GeomRefToPtr(m_hitmanAs))
        {
            AddCUIAction(this,
                g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "TakeClothes"),
                g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "TakeClothes"),
                static_cast<long>(ACTION_TYPE_CHANGE_CLOTHES), m_takeClothes,
                g_pSysInterface->m_engine->GeomPtrToRef(this), 40L, 200L);
        }
        m_takeClothesAction = true;
    }
}

void ZTRACKLNKHM2::DisablePickupClothes()
{
    if (m_takeClothesAction)
    {
        RemoveCUIAction(this,
            g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "TakeClothes"));
        m_takeClothesAction = false;
    }
}

void ZTRACKLNKHM2::CalcAnimRemapNames()
{
    ZLNKWHANDS::CalcAnimRemapNames();
    m_reloadPumpgun = FindBestAnim("*reload_shotgun");
    m_pickUp[0] = FindBestAnim("PickUp_Floor_Left");
    m_pickUp[1] = FindBestAnim("PickUp_Floor_Right");
    m_punchHand[0] = FindBestAnim("Punch_Hand_Left_01");
    m_punchHand[1] = FindBestAnim("Punch_Hand_Right_01");
    m_punchRifle[0] = FindBestAnim("Punch_Rifle_01");
    m_punchRifle[1] = FindBestAnim("Punch_Rifle_02");
    m_carryTray = FindBestAnim("Ub_Carry_Tray");
    m_holdBox = FindBestAnim("Ub_hold_box");
    m_holdPizza = FindBestAnim("Ub_Hold_Pizza");
    m_dieForward = FindBestAnim("Die_Forward");
    m_dieBackward = FindBestAnim("Die_Backward");
}

void ZTRACKLNKHM2::OnDamage(SHitInfo* hit)
{
    ZGEOM* source = g_pSysInterface->m_engine->GeomRefToPtr(hit->source);
    if (!source)
        return;
    ZItemWeapon* item = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(hit->item));
    ZItemTemplateWeapon* weapon = static_cast<ZItemTemplateWeapon*>(
        g_pSysInterface->m_engine->GeomRefToPtr(hit->weapon));
    if (!weapon)
        return;
    int type = weapon->GetWeaponType();
    float point[3] = {0, 0, 0};
    GetRootPoint(point);
    float start[3] = {0, 0, 0};
    source->GetRootPoint(start);
    vsub(point, start);

    COLI* collision = hit->collision;
    ZHM2Damage damage;
    damage.type = ZHM2Damage::Projectile;
    damage.amount = vlen(point);
    vcpy(damage.position, collision->cp);
    vcpy(damage.direction, collision->ln);

    ZHM2HitEvent event;
    event.source = hit->source;
    vcpy(event.position, collision->cp);
    vcpy(event.direction, collision->ln);
    event.type = ZHM2Damage::Projectile;
    GetLocalPoint(event.position);
    GetLocalVect(event.direction);

    if (type != ZItemTemplateWeapon::Knife && type != ZItemTemplateWeapon::Piano)
        damage.scale = weapon->CalcDamage(item, damage.amount);
    CalcDamage(&event, &damage);
    SetDamageAnim(&event, &damage, weapon);
    vcpy(event.position, hit->collision->cp);
    vcpy(event.direction, hit->collision->ln);
    event.ammoType = weapon->GetAmmoTemplate(0)->GetAmmoType();
    DamageEvent(&event);
}

void ZTRACKLNKHM2::OnDamage(ZHM2Damage* damage)
{
    ZHM2HitEvent event;
    event.source = damage->source;
    vcpy(event.position, damage->position);
    vcpy(event.direction, damage->direction);
    event.type = damage->type;
    if (event.type >= ZHM2Damage::Punch && event.type <= ZHM2Damage::Strangulation)
        m_bloodChecked = true;

    switch (event.type)
    {
    case ZHM2Damage::Blade:
    case ZHM2Damage::CutThroat:
    {
        ZBloodSpray* spray = ReadSceneGeom<ZBloodSpray>("rBloodSpray");
        float blood = 1.0f;
        if (DecreaseBloodAmount)
            blood = DecreaseBloodAmount(this, 0.0f);
        if (spray)
            spray->AddBloodSpray(this, damage->position, damage->direction, blood == 0.0f);
        // Continue with the world-space spray and surface trace.
    }
    case ZHM2Damage::ChargeClub:
    case ZHM2Damage::ChargeHit:
    {
        COLI hit;
        vcpy(hit.lp, damage->position);
        vcpy(hit.ln, damage->direction);
        GetRootPoint(hit.lp);
        GetRootVect(hit.ln);
        ZBloodSpray* spray = ReadSceneGeom<ZBloodSpray>("rBloodSpray");
        float blood = 1.0f;
        if (DecreaseBloodAmount)
            blood = DecreaseBloodAmount(this, 0.0f);
        if (spray)
            spray->AddBloodSpray(this, hit.lp, hit.ln, blood == 0.0f);
        if (blood != 0.0f)
        {
            ZBloodSplatters* splatters = ReadSceneGeom<ZBloodSplatters>("rBloodSplatters");
            if (splatters)
            {
                vscalar(hit.ln, 350.0f);
                if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                    &hit, GT_StdObjs, GeomCollision::Background, -1, true, false)
                    && (!DecreaseBloodAmount || DecreaseBloodAmount(this, 100.0f) > 0.0f))
                {
                    splatters->CreateBloodSplatter(&hit, (int)(g_pSysInterface->FRand(
                        REH2_SOURCE_FILE, 1199) * 4.0f), 100.0f, false);
                }
            }
        }
        break;
    }
    }

    CalcDamage(&event, damage);
    SetDamageAnim(&event, damage, 0);
    GetRootPoint(event.position);
    GetRootVect(event.direction);
    DamageEvent(&event);
}

void ZTRACKLNKHM2::OnHitObject(COLI* collision)
{
    static struct
    {
        unsigned int ref;
        float distance;
    } sHitInfo;

    float point[3];
    point[0] = point[1] = point[2] = 0.0f;
    GetRootPoint(point);
    sHitInfo.distance = vdist(point, collision->cp);
    sHitInfo.ref = collision->ColiRef;
    ScriptCommand(m_hitObject, &sHitInfo);
}

void ZTRACKLNKHM2::SetScriptUBAnim(AnimHeader* anim, bool enable)
{
    m_useScriptUBAnim = enable;
    if (m_useScriptUBAnim)
        m_scriptUBAnim = anim;
}

void ZTRACKLNKHM2::CalcDamage(ZHM2HitEvent* event, ZHM2Damage* damage)
{
    SIKBoneCollision collision;
    switch (damage->type)
    {
    case ZHM2Damage::Strangulation:
        event->ammoType = -1;
        event->damage = -1;
        break;
    case ZHM2Damage::CutThroat:
        event->damage = -2;
        event->ammoType = -1;
        break;
    case ZHM2Damage::Blade:
        collision = GetBoneCollision(damage->position, damage->direction);
        event->damage = (int)(GetDamageMultForBone(collision.bodyPart) * damage->scale);
        event->ammoType = -2;
        vcpy(event->direction, damage->direction);
        break;
    case ZHM2Damage::Punch:
        collision = GetBoneCollision(damage->position, damage->direction);
        vcpy(event->direction, damage->direction);
        event->damage = (int)damage->scale;
        event->ammoType = 0x7fffffff;
        if (event->damage > 9)
            damage->big = true;
        if (s_bHitmanIsAli)
        {
            event->damage = 100;
            damage->big = true;
            // These are distinct fields. Both builds assign different types here.
            damage->type = ZHM2Damage::Explosion;
            event->type = ZHM2Damage::Projectile;
        }
        break;
    case ZHM2Damage::Projectile:
        collision = GetBoneCollision(damage->position, damage->direction);
        event->damage = (int)(GetDamageMultForBone(collision.bodyPart) * damage->scale + 0.5f);
        event->ammoType = ZItemTemplateAmmo::AmmoNone;
        if (event->damage > 9)
            damage->big = true;
        break;
    case ZHM2Damage::ChargeHit:
        collision = GetBoneCollision(damage->position, damage->direction);
        vcpy(event->direction, damage->direction);
        if (s_bLethalChargeHit)
            event->damage = 100;
        else
            event->damage = 10;
        event->ammoType = ZItemTemplateAmmo::AmmoShotgun;
        damage->big = true;
        break;
    case ZHM2Damage::ChargeClub:
        collision = GetBoneCollision(damage->position, damage->direction);
        vcpy(event->direction, damage->direction);
        if (s_bLethalChargeHit)
            event->damage = 100;
        else
            event->damage = 7;
        event->ammoType = ZItemTemplateAmmo::AmmoMagnum;
        damage->big = true;
        break;
    case ZHM2Damage::Explosion:
        collision = GetBoneCollision(damage->position, damage->direction);
        event->damage = (int)(GetDamageMultForBone(collision.bodyPart) * damage->scale);
        event->ammoType = ZItemTemplateAmmo::AmmoNone;
        if (event->damage > 9)
            damage->big = true;
        break;
    default:
        event->damage = (int)damage->scale;
        event->ammoType = ZItemTemplateAmmo::AmmoNone;
        break;
    }
    event->big = damage->big;
}

void ZTRACKLNKHM2::SetDamageAnim(ZHM2HitEvent* event, ZHM2Damage* damage, ZItemTemplateWeapon* weapon)
{
    SIKBoneCollision collision;
    collision = GetBoneCollision(damage->position, damage->direction);
    event->animation = GetAnimNameFromCollision(&collision, damage->big, weapon);
    float point[3];
    vcpy(point, damage->position);
    GetLocalPoint(point);
    int bone = GetBoneFromPoint(point);
    // This test uses skeleton indices from GetBoneFromPoint.
    if (bone == 17 || (bone >= 43 && bone <= 57))
        collision.bodyPart = 17;
    if (bone == 21 || (bone >= 28 && bone <= 42))
        collision.bodyPart = 21;
    switch (collision.bodyPart)
    {
    case 17: event->bone = 17; break;
    case 21: event->bone = 21; break;
    case BodyPart::LeftLeg: event->bone = 5; break;
    case BodyPart::RightLeg: event->bone = 6; break;
    case BodyPart::LeftArm: event->bone = 3; break;
    case BodyPart::RightArm: event->bone = 4; break;
    case BodyPart::Torso: event->bone = 2; break;
    case BodyPart::Head: event->bone = 1; break;
    default: event->bone = 0; break;
    }
}

void ZTRACKLNKHM2::DamageEvent(ZHM2HitEvent* event)
{
    SendCommand(REH2_REGISTER_MESSAGE("HM2_ProjectileHit", 1452), event, 0);
    if (GetActorState() == Inactive)
    {
        ActivateRagdoll(true, true, false);
        float force;
        switch (event->ammoType)
        {
        case ZItemTemplateAmmo::AmmoNone:
        case ZItemTemplateAmmo::AmmoDosage:
            force = 0.0f;
            break;
        case ZItemTemplateAmmo::AmmoDart:
        case ZItemTemplateAmmo::Ammo22:
            force = 1.0f;
            break;
        case ZItemTemplateAmmo::Ammo556:
            force = 6.0f;
            break;
        case ZItemTemplateAmmo::Ammo762:
        case ZItemTemplateAmmo::AmmoMG:
            force = 14.0f;
            break;
        case ZItemTemplateAmmo::AmmoMagnum:
            force = 25.0f;
            break;
        case ZItemTemplateAmmo::AmmoShotgun:
            force = 15.0f;
            break;
        case ZItemTemplateAmmo::AmmoSniper:
        case ZItemTemplateAmmo::Ammo50:
            force = 3.0f;
            break;
        default:
            force = 10.0f;
            break;
        }
        if (event->type == ZHM2Damage::Punch)
            force = 20.0f;
        if (s_bHitmanIsAli)
            force = 50.0f;
        HitRagdoll(event->position, event->direction, force * m_baseForce * 0.1f);
    }
}

void ZTRACKLNKHM2::EnableDrag(bool keepMovePool)
{
    if (!m_dragEnabled)
    {
        m_dragEnabled = true;
        AddCUIAction(this,
            g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "Drag"),
            g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "Drag"),
            static_cast<long>(ACTION_TYPE_DRAG_BODY), 0, 0, 0L, 150L);
    }
    if (!keepMovePool)
        EnableMovePool(false);
}

void ZTRACKLNKHM2::DisableDrag(bool keepMovePool)
{
    if (m_dragEnabled)
    {
        RemoveCUIAction(this,
            g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "Drag"));
        m_dragEnabled = false;
    }
    if (!keepMovePool)
    {
        ZPlayer* player = static_cast<ZPlayer*>(g_pSysInterface->m_engine->GeomRefToPtr(
            ReadSceneCom("HitmanGround")));
        if (player && player->m_dragBody == g_pSysInterface->m_engine->GeomPtrToRef(this))
        {
            player->DragBody(0);
            DisableDrag(true);
        }
        EnableMovePool(true);
    }
}

void ZTRACKLNKHM2::StartDrag(REF ref)
{
    m_dragParticle = 0;
    m_dragger = ref;
    ZGEOM* dragger = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (dragger->IsDerivedFrom(ZLNKOBJ::TypeID))
        m_dragBone = static_cast<ZLNKOBJ*>(dragger)->GetBoneNrFromId(BoneId::LEFT_HAND);
    else
        m_dragBone = -1;
    DisableDrag(true);
    AddCUIAction(this,
        g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "DropBody"),
        g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "DropBody"),
        static_cast<long>(ACTION_TYPE_DROP_BODY), 0, 0, 0L, 270L);
}

void ZTRACKLNKHM2::EndDrag()
{
    m_boneModifier->UnfixParticle(RagdollParticle::RightWrist);
    m_boneModifier->UnfixParticle(RagdollParticle::LeftWrist);
    m_boneModifier->UnfixParticle(RagdollParticle::RightAnkle);
    m_boneModifier->UnfixParticle(RagdollParticle::LeftAnkle);
    m_dragParticle = 0;
    ActivateRagdoll(true, true, true);
    m_dragger = 0;
    RemoveCUIAction(this,
        g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Actions", "DropBody"));
    EnableDrag(true);
}

const char* ZTRACKLNKHM2::GetAnimNameFromCollision(SIKBoneCollision* collision, bool big,
                                                  ZItemTemplateWeapon* info)
{
    if (info)
        info->GetWeaponType();
    if (IsDerivedFrom(ZPlayer::TypeID))
        big = false;

    return HitAnimation(this, collision, big, true);
}

void ZTRACKLNKHM2::Bite(const char* name, float frame, float damage)
{
    AnimHeader* anim = FindBestAnim(name);
    if (!CheckActionQueue(-1))
        AddActionToQueue(new ZHitmanActionBite(0x3f9, this, anim, frame, damage));
}

void ZTRACKLNKHM2::Punch()
{
    if ((unsigned int)ReadSceneCom("HitmanDisabled"))
        return;
    float damage = 5.0f;
    float frame;
    AnimHeader* anim;
    ZItemWeapon* weapon = GetRHandWeapon();
    ZItemTemplateWeapon* info = weapon ? weapon->GetWeaponTemplate() : 0;
    if (info && info->GetItemHands() == IH_TWOHANDED)
    {
        if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 1726) > 0.5f)
        {
            anim = m_punchRifle[0];
            frame = 13.0f;
        }
        else
        {
            anim = m_punchRifle[1];
            frame = 12.0f;
        }
        damage = 10.0f;
    }
    else
    {
        anim = g_pSysInterface->FRand(REH2_SOURCE_FILE, 1738) > 0.5f
            ? m_punchHand[0] : m_punchHand[1];
        frame = 8.0f;
    }
    if (!CheckActionQueue(-1) && anim)
        AddActionToQueue(new ZHitmanActionPunch(0x3fa, this, anim, frame, damage));
}

// Both overloads use the same test. A negative distance other than -1
// requests the point nearest that distance from the actor.
template<class T>
static inline void CheckCoverPoint(ZTRACKLNKHM2* actor, REF ref, T target,
                                   float distance, bool check, REF& result, float& nearest)
{
    ZWaypointCover* cover = static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (cover->IsDerivedFrom(ZWaypointCover::TypeID))
    {
        float d = cover->GetDistance(actor);
        bool valid = cover->IsCover(target, actor, check);
        if (distance != -1.0f && distance < 0.0f)
        {
            if (valid && fast_fabs(-distance - d) < nearest)
            {
                result = ref;
                nearest = fast_fabs(-distance - d);
            }
        }
        else if (valid && d < nearest)
        {
            result = ref;
            nearest = d;
        }
    }
}

static inline bool WaypointUnavailable(REF result, float distance, float nearest)
{
    return (distance > 0.0f && distance < nearest) || !result;
}

unsigned int ZTRACKLNKHM2::GetClosestCoverPoint(unsigned int target, float distance, bool check)
{
    ZLIST* list = FindNamedList("WaypointCoverList");
    if (!list)
        return 0;

    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(target);
    REF result = 0;
    float nearest = 1.0e38f;
    if (list->m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(list->m_refs, run, ref)
        {
            CheckCoverPoint(this, ref, geom, distance, check, result, nearest);
        }
    }
    if (WaypointUnavailable(result, distance, nearest))
        return 0;
    static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(result))->m_occupied = true;
    return result;
}

unsigned int ZTRACKLNKHM2::GetClosestCoverPoint(float x, float y, float z, float distance, bool check)
{
    ZLIST* list = FindNamedList("WaypointCoverList");
    if (!list)
        return 0;

    float point[3] = { x, y, z };
    REF result = 0;
    float nearest = 1.0e38f;
    if (list->m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(list->m_refs, run, ref)
        {
            CheckCoverPoint(this, ref, point, distance, check, result, nearest);
        }
    }
    if (WaypointUnavailable(result, distance, nearest))
        return 0;
    static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(result))->m_occupied = true;
    return result;
}

int ZTRACKLNKHM2::GetCoverPointType(unsigned int ref)
{
    if (ref)
        return static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(ref))->m_type;
    return -1;
}

void ZTRACKLNKHM2::ReleaseCoverPoint(unsigned int ref)
{
    if (ref)
        static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(ref))->m_occupied = false;
}

bool ZTRACKLNKHM2::CoverPointsExist()
{
    if (FindNamedList("WaypointCoverList"))
        return true;
    return false;
}

bool ZTRACKLNKHM2::IsCoverValid(unsigned int ref, unsigned int target)
{
    if (ref)
    {
        ZWaypointCover* cover = static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(target);
        if (cover->IsDerivedFrom(ZWaypointCover::TypeID))
            return cover->IsCoverValid(geom);
    }
    return false;
}

void ZTRACKLNKHM2::SetHeightPenalty(unsigned int ref, float penalty, float height)
{
    if (ref)
    {
        ZWaypointCover* cover = static_cast<ZWaypointCover*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        if (cover->IsDerivedFrom(ZWaypointCover::TypeID))
            cover->SetHeightPenalty(penalty, height);
    }
}

unsigned int ZTRACKLNKHM2::GetClosestAlarmPoint(int state, float distance)
{
    ZLIST* list = FindNamedList("WaypointAlarmList");
    if (!list)
        return 0;

    REF result = 0;
    float nearest = 1.0e38f;
    if (list->m_refs)
    {
        RefRun run;
        REH2_FOR_EACH_REF(list->m_refs, run, ref)
        {
            ZWaypointAlarm* alarm = static_cast<ZWaypointAlarm*>(
                g_pSysInterface->m_engine->GeomRefToPtr(ref));
            if (alarm->IsDerivedFrom(ZWaypointAlarm::TypeID) && !alarm->IsOccupied())
            {
                float d = alarm->GetDistance(this);
                if (state == alarm->GetAlarmState() && d < nearest)
                {
                    result = ref;
                    nearest = d;
                }
            }
        }
    }
    if (WaypointUnavailable(result, distance, nearest))
        return 0;
    static_cast<ZWaypointAlarm*>(g_pSysInterface->m_engine->GeomRefToPtr(result))->SetOccupied(true);
    return result;
}

void ZTRACKLNKHM2::ReleaseAlarmPoint(unsigned int ref)
{
    if (ref)
        static_cast<ZWaypointAlarm*>(g_pSysInterface->m_engine->GeomRefToPtr(ref))->SetOccupied(false);
}

int ZTRACKLNKHM2::GetAlarmPointType(unsigned int ref)
{
    if (ref)
        return static_cast<ZWaypointAlarm*>(g_pSysInterface->m_engine->GeomRefToPtr(ref))->GetAlarmType();
    return -1;
}

int ZTRACKLNKHM2::Slash(AnimHeader* anim, float scale, float start, float end)
{
    int result = 0;
    ZItemWeapon* weapon = GetRHandWeapon();
    if (anim && weapon && !CheckActionQueue(-1))
        AddActionToQueue(new ZHitmanActionSlash(0x3fa, this, anim, weapon, scale, &result, start, end));
    return result;
}
