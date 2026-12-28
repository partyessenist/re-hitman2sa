#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\zhitman2actions.cpp"

#include <stdlib.h>
#include <string.h>
#include "engine/geomsbase/baseevent.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundevent.h"
#include "engine/system/sysmemnew.h"
#include "hitman2/background/clothbundle.h"
#include "hitman2/characters/levelcontrol.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/timetype_math.inl"
#include "hitman2/characters/zhitman2actions.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsextend/zitem.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/zstdlib/zanimfile.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "hitman2/characters/damage.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysinput.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "hitman2/background/doors.h"
#include "hitman2/gui/guimain_inline.h"
#include "engine/geomsbase/zsndobj.h"
#include "hitman2/characters/zhitman2actions_inline.h"
#include "hitman2/characters/hitmanground.h"
#include "hitman2/characters/tracklnk_hm2.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsextend/zactor.h"
#include "engine/geomsextend/itemgroups_inline.h"
#include "engine/dynamics/rigidbody_inline.h"

// Both stream methods have separate empty bodies in these action classes.
#define EMPTY_ACTION_STREAMS(type) \
    void type::Save(ZSaveGame&) {} \
    void type::Load(ZLoadGame&) {}

ZHitmanActionPunch::ZHitmanActionPunch(unsigned int id, ZLNKWHANDS* owner, AnimHeader* anim,
                                       float frame, float damage)
    : ZHitmanBaseAction(id), m_owner(owner), m_anim(anim), m_frame(frame), m_damage(damage)
{
}

static inline void PlaySwing(unsigned int ref, int line, float delay = 0.2f, float pitch = 150.0f)
{
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            sound->m_delay = delay;
            sound->SetPitch((int)((g_pSysInterface->FRand(
                REH2_SOURCE_FILE, line) - 0.5f) * pitch));
        }
    }
}

ZHitmanActionPunch::~ZHitmanActionPunch()
{
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
    {
        static_cast<ZHITMAN2*>(m_owner)->m_fireLatched = false;
        static_cast<ZHITMAN2*>(m_owner)->m_punching = false;
    }
}

static inline void StartPunch(ZLNKWHANDS* owner, AnimHeader* const& anim, const float& frame)
{
    ZBoneAnim* track = owner->ActivateAnimSegment(
        anim, ZBoneAnim::StartNow | ZBoneAnim::BlockMovementAnim,
        0.0f, (float)AnimFrameSpan(anim), 1.0f);
    track->AddCallBackAlways(frame, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    track->AddCallBackAlways((float)AnimFrameSpan(anim),
        static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
}

bool ZHitmanActionPunch::Execute()
{
    StartPunch(m_owner, m_anim, m_frame);
    m_callbacks = 2;
    unsigned int ref = 0;
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        ref = static_cast<ZHITMAN2*>(m_owner)->PlayHMSound("*Swing*");
    else if (m_owner->IsDerivedFrom(ZActor::TypeID))
        ref = static_cast<ZTRACKLNKHM2*>(m_owner)->PlaySound("*Swing*");
    PlaySwing(ref, 84);
    m_owner->GetIKBonePos(m_owner->RHandBoneIndex(), m_hand);
    m_owner->GetRootPoint(m_hand);
    return true;
}

bool ZHitmanActionPunch::CallBack()
{
    if (--m_callbacks)
    {
        float matrix[9], point[3], delta[3];
        m_owner->GetIKBoneMatPos(m_owner->RHandBoneIndex(), matrix, point);
        m_owner->GetRootMatPos(matrix, point);
        vsub(delta, point, m_hand);
        vscalar(delta, 0.2f);
        vadd(point, delta);
        if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
            static_cast<ZHITMAN2*>(m_owner)->m_lastPunch = g_pSysInterface->m_frameTime;
        if (CheckEnemyImpact(m_hand, point, 40.0f, static_cast<Impact>(&ZHitmanActionPunch::ImpactCallback), m_owner) &&
            m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
            static_cast<ZHITMAN2*>(m_owner)->m_punching = true;
        return true;
    }
    return false;
}

// These four callbacks have bool member-pointer signatures in CheckEnemyImpact.
// Both reference compilers leave the return register unset after the final call
// or pitch calculation. Falling through preserves that behavior for VC6 only.
static inline void LocalImpact(ZLNKWHANDS* target, float* point, float* direction)
{
    target->GetLocalPoint(point);
    target->GetLocalVect(direction);
    vnorm(direction);
}

static inline void PlayImpactSound(ZLNKWHANDS* target, char* name, int line)
{
    unsigned int ref = 0;
    if (target->IsDerivedFrom(ZHITMAN2::TypeID))
        ref = static_cast<ZHITMAN2*>(target)->PlayHMSound(name);
    else if (target->IsDerivedFrom(ZActor::TypeID) && static_cast<ZTRACKLNKHM2*>(target)->GetActorState())
        ref = static_cast<ZTRACKLNKHM2*>(target)->PlaySound(name);
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
            sound->SetPitch((int)((g_pSysInterface->FRand(
                REH2_SOURCE_FILE, line) - 0.5f) * 50.0f));
    }
}

// Removing the inline x87 helpers makes VC6 treat missing returns as a hard
// error. Keep this diagnostic visible in the scalar comparison build.

#ifdef REH2_VECTOR_SCALAR
#pragma warning(push)
#pragma warning(1:4716)
#endif
bool ZHitmanActionPunch::ImpactCallback(ZLNKWHANDS* target, const float* from, const float* to, float fraction)
{
    target->Parent();
    float point[3], direction[3];
    vpul(point, from, to, fraction);
    vsub(direction, to, from);
    LocalImpact(target, point, direction);
    SendDamage(target, point, direction);
    PlayImpactSound(target, "*Punch*", 170);
}
#ifdef REH2_VECTOR_SCALAR
#pragma warning(pop)
#endif

void ZHitmanActionPunch::SendDamage(ZGEOM* target, float* point, float* direction)
{
    ZHM2Damage damage(ZHM2Damage::Punch, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    vcpy(damage.position, point);
    vcpy(damage.direction, direction);
    float scale = m_damage;
    damage.scale = scale;
    target->SendCommand(REH2_REGISTER_MESSAGE("MSG_DAMAGE", 180), &damage, 0);
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        g_pSysInput->StartGCEffect(0, static_cast<ZHITMAN2*>(m_owner)->m_punchEffect);
}

EMPTY_ACTION_STREAMS(ZHitmanActionPunch)

ZHitmanActionPunchWeapon::ZHitmanActionPunchWeapon(unsigned int id, ZLNKWHANDS* owner,
    AnimHeader* anim, float frame, ZItemWeapon* weapon, float damage)
    : ZHitmanBaseAction(id), m_weapon(weapon), m_owner(owner), m_anim(anim), m_frame(frame), m_damage(damage)
{
}

bool ZHitmanActionPunchWeapon::Execute()
{
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        static_cast<ZHITMAN2*>(m_owner)->m_punching = true;
    StartPunch(m_owner, m_anim, m_frame);
    m_callbacks = 2;
    unsigned int ref = 0;
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        ref = static_cast<ZHITMAN2*>(m_owner)->PlayHMSound("*Swing*");
    else if (m_owner->IsDerivedFrom(ZActor::TypeID))
        ref = static_cast<ZTRACKLNKHM2*>(m_owner)->PlaySound("*Swing*");
    if (ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
            sound->m_delay = 0.2f;
    }
    m_owner->GetIKBonePos(m_owner->RHandBoneIndex(), m_hand);
    m_owner->GetRootPoint(m_hand);
    return true;
}

bool ZHitmanActionPunchWeapon::CallBack()
{
    if (--m_callbacks)
    {
        float matrix[9], point[3];
        m_owner->GetIKBoneMatPos(m_owner->RHandBoneIndex(), matrix, point);
        m_owner->GetRootMatPos(matrix, point);
        if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
            static_cast<ZHITMAN2*>(m_owner)->m_lastPunch = g_pSysInterface->m_frameTime;
        if (CheckEnemyImpact(m_hand, point, 40.0f, static_cast<Impact>(&ZHitmanActionPunchWeapon::ImpactCallback), m_owner) &&
            m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
            static_cast<ZHITMAN2*>(m_owner)->m_punching = true;
        return true;
    }
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
    {
        static_cast<ZHITMAN2*>(m_owner)->m_fireLatched = false;
        static_cast<ZHITMAN2*>(m_owner)->m_punching = false;
    }
    return false;
}

#ifdef REH2_VECTOR_SCALAR
#pragma warning(push)
#pragma warning(1:4716)
#endif
bool ZHitmanActionPunchWeapon::ImpactCallback(ZLNKWHANDS* target, const float* from, const float* to, float fraction)
{
    target->Parent();
    float point[3], direction[3];
    vpul(point, from, to, fraction);
    float matrix[9], position[3];
    m_owner->GetRootTM(matrix, position);
    vcpy(direction, matrix);
    vneg(direction);
    direction[1] += 0.4f;
    LocalImpact(target, point, direction);
    SendDamage(target, point, direction);
    PlayImpactSound(target, "*Punch_Rifle*", 321);
}
#ifdef REH2_VECTOR_SCALAR
#pragma warning(pop)
#endif

void ZHitmanActionPunchWeapon::SendDamage(ZGEOM* target, float* point, float* direction)
{
    ZHM2Damage damage(ZHM2Damage::Punch, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    vcpy(damage.position, point);
    vcpy(damage.direction, direction);
    float scale = m_damage;
    damage.scale = scale;
    target->SendCommand(REH2_REGISTER_MESSAGE("MSG_DAMAGE", 332), &damage, 0);
}

EMPTY_ACTION_STREAMS(ZHitmanActionPunchWeapon)

ZHitmanActionPoison::ZHitmanActionPoison(unsigned int id, ZLNKWHANDS* owner,
                                         AnimHeader* anim, REF item)
    : ZHitmanBaseAction(id), m_owner(owner), m_anim(anim), m_item(item)
{
    m_stage = 0;
}

bool ZHitmanActionPoison::Execute()
{
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        static_cast<ZHITMAN2*>(m_owner)->m_illegal = true;
    ZBoneAnim* link = m_owner->ActivateAnim(m_anim, ZBoneAnim::StartNow);
    link->AddCallBackAlways(14.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    link->AddCallBackAlways(80.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    return true;
}

void ZHitmanActionPoison::ShowPoison()
{
    m_owner->AttachLHandItem(m_item);
    ZItem* item = REH2_RESOLVE_ITEM(m_item);
    item->SetState(IS_SHOW, 0);
    item->SetState(IS_NORMAL, 0);
    ZLIST* tracks = FindNamedList("TrackLinkObjects");
    // Both builds pass the event ID first and truncate the owner reference.
    tracks->SendCommand(REH2_REGISTER_MESSAGE("Msg_SendVisiblePing", 509),
        (unsigned short)g_pSysInterface->m_engine->GeomPtrToRef(m_owner), 0);
}

void ZHitmanActionPoison::HidePoison()
{
    m_owner->AttachLHandItem(0);
    ZItem* item = REH2_RESOLVE_ITEM(m_item);
    item->SetState(IS_HIDE, 0);
}

bool ZHitmanActionPoison::CallBack()
{
    if (!m_stage)
    {
        ShowPoison();
        ++m_stage;
        return true;
    }
    HidePoison();
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        static_cast<ZHITMAN2*>(m_owner)->m_illegal = false;
    return false;
}

void ZHitmanActionPoison::Save(ZSaveGame& game)
{
    game << g_pSysInterface->m_engine->GeomPtrToRef(m_owner);
    game << ConvPtr(m_anim);
    game << m_item;
    game << m_stage;
}

void ZHitmanActionPoison::Load(ZLoadGame& game)
{
    unsigned int ref;
    game >> ref;
    m_owner = static_cast<ZLNKWHANDS*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    game >> ref;
    m_anim = static_cast<AnimHeader*>(ResolveReference(ref));
    game >> m_item;
    game >> m_stage;
}

ZHitmanActionAttachBomb::ZHitmanActionAttachBomb(unsigned int id, ZHITMAN2* owner,
    AnimHeader* anim, REF item, float distance)
    : ZHitmanBaseAction(id), m_owner(owner), m_anim(anim), m_item(item), m_distance(distance), m_ladder(false)
{
}

bool ZHitmanActionAttachBomb::CanDo()
{
    float distance = GetDistanceToCar();
    if (distance > 0.0 && distance < m_distance)
    {
        if (CalcBombAttachPosition())
            return true;
    }
    // SLUS and Windows both repeat the range test on failure.
    else if (distance > m_distance)
        return false;
    return false;
}

bool ZHitmanActionAttachBomb::Execute()
{
    if (!strcmp(m_anim->Name, "Place_Bomb_From_Ladder"))
    {
        m_ladder = true;
        GetDistanceToCar();
        CalcBombAttachPosition();
        ZBoneAnim* track = m_owner->ActivateAnim(m_anim, ZBoneAnim::StartNow);
        track->AddCallBackAlways(200.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        m_owner->m_fireLatched = true;
        return true;
    }
    if (CanDo())
    {
        ZBoneAnim* track = m_owner->ActivateAnim(m_anim, ZBoneAnim::StartNow);
        track->AddCallBackAlways(77.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        m_owner->m_fireLatched = true;
        return true;
    }
    return false;
}

static inline ZGEOM* FindBombBox(REF ref, ZGROUP*& car)
{
    car = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    return car->FindGeom("PlaceBombBox", 0);
}

static inline float DistanceToBox(ZGEOM* box, ZHITMAN2* const& owner)
{
    M33 matrix;
    V3 position;
    box->GetRootTM(matrix, position);
    owner->GetLocalPoint(position);
    return vlen(position);
}

float ZHitmanActionAttachBomb::GetDistanceToCar()
{
    REF ref = ReadSceneCom("BombableVehicles");
    ZLIST* cars = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (cars && cars->IsDerivedFrom(ZLIST::TypeID))
    {
        REF closest = cars->m_refs->GetRefNr(0);
        m_box = FindBombBox(closest, m_car);
        if (m_box)
        {
            float best = DistanceToBox(m_box, m_owner);
            if (cars->m_refs)
            {
                RefRun it;
                REH2_FOR_EACH_REF(cars->m_refs, it, current)
                {
                    m_box = FindBombBox(current, m_car);
                    float distance = DistanceToBox(m_box, m_owner);
                    if (distance < best)
                    {
                        best = distance;
                        closest = current;
                    }
                }
            }
            m_box = FindBombBox(closest, m_car);
            return best;
        }
    }
    return -1.0f;
}

bool ZHitmanActionAttachBomb::CalcBombAttachPosition()
{
    float matrix[9], position[3], direction[3], start[3];
    m_owner->GetRootTM(matrix, position);
    if (m_ladder)
    {
        vcpy(direction, matrix + 3);
        vscalar(direction, direction, 300.0f);
    }
    else
    {
        vcpy(direction, matrix);
        vscalar(direction, direction, -300.0f);
    }

    // Keep the world ray for the contact point. Intersect in box coordinates.
    {
        float delta[3], size[3], point[3], t;
        position[1] += 50.0;
        vcpy(delta, direction);
        vcpy(start, position);
        m_box->GetLocalPoint(position);
        m_box->GetLocalVect(direction);
        vcpy(size, m_box->m_pBaseGeom->Size());
        LineVS_AABB(-size[0], -size[1], -size[2], size[0], size[1], size[2],
            position[0], position[1], position[2], direction[0], direction[1], direction[2], &t);
        if (t > 0.0 && t < 1.0)
        {
            float boxMatrix[9], facing[9], boxPosition[3], local[3];
            m_box->GetRootTM(boxMatrix, boxPosition);
            vscalar(point, delta, t);
            vadd(point, start);
            vcpy(m_position, point);
            vcpy(local, point);
            m_box->GetLocalPoint(local);
            vscalar(local, boxMatrix + 3, -(local[1] + size[1]));
            vadd(m_position, local);
            if (position[2] > 0.0f)
                createmat(facing, boxMatrix, boxMatrix + 3);
            else
            {
                vneg(boxMatrix);
                createmat(facing, boxMatrix, boxMatrix + 3);
            }
            if (!m_ladder)
            {
                vscalar(boxPosition, facing, 60.0f);
                vadd(point, boxPosition);
                m_owner->MoveToMatPos(facing, point);
                if (vdot(matrix + 6, boxMatrix + 6) < 0.0f)
                {
                    vcpy(local, boxMatrix);
                    vneg(local);
                    vscalar(local, 40.0f);
                    vadd(m_position, local);
                }
            }
            return true;
        }
    }
    return false;
}

bool ZHitmanActionAttachBomb::CallBack()
{
    ZItem* item = REH2_RESOLVE_ITEM(m_item);
    float matrix[9], position[3];
    m_car->GetRootTM(matrix, position);
    item->SetState(IS_NORMAL, 0);
    m_owner->AttachRHandItem(0);
    item->SetItemOwner(0, 0, true);
    item->EnablePickup(false);
    item->m_pBaseGeom->MakeDynamic(false);
    m_car->AttachGeom(item, false, true);
    item->SetRootTM(matrix, m_position);
    item->GetRootTM(matrix, position);
    m_car->GetLocalPoint(position);
    position[1] -= 8.0;
    item->SetPos(position);
    item->m_pBaseGeom->CalcMaxMin();
    m_owner->SendCommand(REH2_REGISTER_MESSAGE("MSG_REMOVEITEMFROMINVENTORY", 842),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(item), 0);
    m_owner->SendCommand(item, REH2_REGISTER_MESSAGE("MSG_BombActivated", 843),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_car));
    CGuiMain* gui = GetGuiMain();
    if (gui)
        gui->ActionDroppedItem(item);
    m_owner->m_fireLatched = false;
    NotifyActors();
    ZHITMAN2* owner = m_owner;
    owner->m_bomb = g_pSysInterface->m_engine->GeomPtrToRef(item);
    m_owner->PlayHMSound("*PickUpItem*");
    return false;
}

void ZHitmanActionAttachBomb::NotifyActors()
{
    ZLIST* tracks = FindNamedList("TrackLinkObjects");
    if (tracks)
        tracks->SendCommandRecursive(REH2_REGISTER_MESSAGE("MSG_ATTACHINGBOMB", 879), 0, 0);
}

void ZHitmanActionAttachBomb::Save(ZSaveGame& game)
{
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(m_owner);
    game << ref;
    ref = ConvPtr(m_anim);
    game << ref;
    ref = g_pSysInterface->m_engine->GeomPtrToRef(m_car);
    game << ref;
    game << m_item;
    game << m_position;
    ref = g_pSysInterface->m_engine->GeomPtrToRef(m_box);
    game << ref;
    game << m_distance;
    game << m_ladder;
}

void ZHitmanActionAttachBomb::Load(ZLoadGame& game)
{
    unsigned int ref;
    game >> ref;
    m_owner = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    game >> ref;
    m_anim = static_cast<AnimHeader*>(ResolveReference(ref));
    game >> ref;
    m_car = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    game >> m_item;
    game >> m_position;
    game >> ref;
    m_box = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    game >> m_distance;
    game >> m_ladder;
}

ZHitmanActionStab::ZHitmanActionStab(unsigned int id, int sequence, ZHITMAN2* owner,
                                     ZLNKWHANDS* target, AnimHeader* stab, AnimHeader* cut)
    : ZHitmanBaseAction(id), m_stab(stab), m_cut(cut), m_owner(owner), m_target(target),
      m_sequence(sequence)
{
}

static inline void PlayActionSound(ZLNKWHANDS* target, char* name, float delay, float pitch, int line)
{
    unsigned int ref = 0;
    if (target->IsDerivedFrom(ZHITMAN2::TypeID))
        ref = static_cast<ZHITMAN2*>(target)->PlayHMSound(name);
    else if (target->IsDerivedFrom(ZActor::TypeID))
        ref = static_cast<ZTRACKLNKHM2*>(target)->PlaySound(name);
    PlaySwing(ref, line, delay * 0.001f, pitch);
}

static void __fastcall SendActorExecuteAnimation(ZGEOM* target, char* animation);

inline bool ZHitmanActionStab::TryCutThroat()
{
    if (FrameDifference(g_pSysInterface->m_frameTime, m_owner->m_fireTime) > 1.0f)
    {
        ExecuteCutThroat();
        PlaySound(m_target, "*Stab*", 200.0f, 100.0f);
        return true;
    }
    m_owner->m_fireLatched = false;
    m_owner->m_fireTime = g_pSysInterface->m_frameTime;
    return false;
}

bool ZHitmanActionStab::Execute()
{
    PlaySound(m_owner, "*Swing*", 400.0f, 50.0f);
    if (m_owner->m_modes[0] == ZHITMAN2::FirstPerson)
    {
        if (m_target && fast_fabs(m_target->GetAngleToObject(
                g_pSysInterface->m_engine->GeomPtrToRef(m_owner))) > 140.0f)
        {
            if (!TryCutThroat())
                return false;
        }
        else
            ExecuteStabFirstPersonMode();
    }
    else if (!m_target)
        ExecuteStabNoEnemy();
    else if (fast_fabs(m_target->GetAngleToObject(
            g_pSysInterface->m_engine->GeomPtrToRef(m_owner))) > 140.0f)
    {
        if (!TryCutThroat())
            return false;
    }
    else
    {
        float ownerMatrix[9], ownerPos[3], targetMatrix[9], targetPos[3];
        m_owner->GetRootCenter(ownerMatrix, ownerPos);
        m_target->GetRootCenter(targetMatrix, targetPos);
        if (vdist(ownerPos, targetPos) < 90.0f)
            ExecuteStabCloseDistance();
        else
            ExecuteStabLongDistance();
    }
    m_owner->GetIKBonePos(m_owner->RHandBoneIndex(), m_hand);
    m_owner->GetRootPoint(m_hand);
    m_owner->m_fireTime = g_pSysInterface->m_frameTime;
    return true;
}

bool ZHitmanActionStab::CallBack()
{
    float position[3] = {0.0f, 0.0f, 0.0f};
    if (m_mode == 3)
        Damage(position, 0);
    else if (HitLocation(position))
        PlaySound(m_target, "*Stab*", 0.0f, 100.0f);
    if (m_mode == 3)
        m_owner->m_flags &= ~MoveKillAction;
    m_owner->m_fireLatched = false;
    return false;
}

inline void ZHitmanActionStab::StabSegment(float start, float end, float impact)
{
    ZBoneAnim* track = m_owner->ActivateAnimSegment(m_stab, ZBoneAnim::StartNow, start, end, 1.0f);
    track->AddCallBackAlways(impact, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
}

void ZHitmanActionStab::ExecuteStabNoEnemy()
{
    m_mode = 0;
    switch (m_sequence % 3)
    {
    case 0:
        StabSegment(49.0f, 72.0f, 62.0f);
        break;
    case 1:
        StabSegment(75.0f, 100.0f, 86.0f);
        break;
    case 2:
        StabSegment(100.0f, 129.0f, 111.0f);
        break;
    }
}

void ZHitmanActionStab::ExecuteStabCloseDistance()
{
    m_mode = 1;
    switch (m_sequence % 4)
    {
    case 0:
        StabSegment(49.0f, 72.0f, 62.0f);
        break;
    case 1:
        StabSegment(75.0f, 100.0f, 86.2f);
        break;
    case 2:
        StabSegment(100.0f, 129.0f, 111.0f);
        break;
    case 3:
        StabSegment(129.0f, 180.0f, 141.0f);
        break;
    }
}

void ZHitmanActionStab::ExecuteStabLongDistance()
{
    m_mode = 2;
    switch (m_sequence % 2)
    {
    case 0:
        StabSegment(0.0f, 27.0f, 14.0f);
        break;
    case 1:
        StabSegment(27.0f, 49.0f, 37.0f);
        break;
    }
}

void ZHitmanActionStab::ExecuteCutThroat()
{
    m_mode = 3;
    ZBoneAnim* track = m_owner->ActivateAnim(m_cut, ZBoneAnim::StartNow);
    track->AddCallBackAlways(8.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    m_owner->SetFireTime(g_pSysInterface->m_frameTime);
    m_owner->m_flags |= MoveKillAction;
    static_cast<ZActor*>(m_target)->EnableMovePool(false);
    SnapTargetToPos();
    SendActorExecuteAnimation(m_target, "Die_Throat_Cut");
}

void ZHitmanActionStab::ExecuteStabFirstPersonMode()
{
    StabSegment(0.0f, 11.0f, 4.0f);
}

void ZHitmanActionStab::Damage(float* point, float* direction)
{
    COLI hit;
    vcpy(hit.cp, point);
    float matrix[9], position[3];
    if (direction)
        vcpy(hit.ln, direction);
    else
    {
        m_owner->GetRootTM(matrix, position);
        vcpy(hit.ln, matrix + 3);
    }
    ZHM2Damage damage(ZHM2Damage::Blade, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    vcpy(damage.position, hit.cp);
    vcpy(damage.direction, hit.ln);
    damage.scale = 14.0f;
    if (m_mode == 3)
    {
        vcpy(damage.position, position);
        vcpy(damage.direction, hit.ln);
        damage.type = ZHM2Damage::CutThroat;
    }
    m_owner->SendCommand(m_target, REH2_REGISTER_MESSAGE("MSG_DAMAGE", 1200), &damage);
}

bool ZHitmanActionStab::HitLocation(float*)
{
    float matrix[9], point[3];
    m_owner->GetIKBoneMatPos(m_owner->RHandBoneIndex(), matrix, point);
    m_owner->GetRootMatPos(matrix, point);
    return CheckEnemyImpact(m_hand, point, 10.0f, static_cast<Impact>(&ZHitmanActionStab::ImpactCallback), m_owner);
}

#ifdef REH2_VECTOR_SCALAR
#pragma warning(push)
#pragma warning(1:4716)
#endif
bool ZHitmanActionStab::ImpactCallback(ZLNKWHANDS* target, const float* from, const float* to, float fraction)
{
    float point[3], direction[3];
    vpul(point, from, to, fraction);
    vsub(direction, to, from);
    LocalImpact(target, point, direction);
    m_target = target;
    Damage(point, direction);
}

EMPTY_ACTION_STREAMS(ZHitmanActionStab)
#ifdef REH2_VECTOR_SCALAR
#pragma warning(pop)
#endif

void ZHitmanActionStab::SnapTargetToPos()
{
    if (strcmp(objectName(m_target->Parent()), "ScareCrow"))
    {
        float offset[3] = {0.0f, 0.0f, -20.0f};
        float matrix[9], position[3];
        m_owner->GetRootTM(matrix, position);
        m_owner->GetRootPoint(offset);
        m_target->SetRootTM(matrix, offset);
    }
}

void ZHitmanActionStab::PlaySound(ZLNKWHANDS* target, char* name, float delay, float pitch)
{
    PlayActionSound(target, name, delay, pitch, 1274);
}

ZHitmanActionSlash::ZHitmanActionSlash(unsigned int id, ZLNKWHANDS* owner, AnimHeader* anim,
                                       ZItemWeapon* weapon, float scale, int* result, float start, float end)
    : ZHitmanBaseAction(id), m_anim(anim), m_owner(owner), m_start(start), m_end(end),
      m_scale(scale), m_weapon(weapon)
{
    if (m_end < 0.0f)
        m_end = (float)AnimFrameSpan(anim);
    m_track = owner->ActivateAnimSegment(anim, ZBoneAnim::StartNow,
        0.0f, (float)AnimFrameSpan(anim), 1.0f);
    *result = m_track->m_animID;
    m_hit = false;
    m_target = 0;
}

bool ZHitmanActionSlash::Execute()
{
    m_track->AddCallBackAlways(m_start, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        PlaySwing(static_cast<ZHITMAN2*>(m_owner)->PlayHMSound("*Swing*"), 1321);
    return true;
}

bool ZHitmanActionSlash::CallBack()
{
    if (!m_owner->GetRHandItem())
        return false;
    float point[3];
    m_hit = HitLocation(point);
    if (m_hit)
    {
        if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
            static_cast<ZHITMAN2*>(m_owner)->m_fireLatched = false;
        return false;
    }
    if (++m_start < m_end)
    {
        m_track->AddCallBackAlways(m_start, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        return true;
    }
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        static_cast<ZHITMAN2*>(m_owner)->m_fireLatched = false;
    return false;
}

void ZHitmanActionSlash::Damage(float* point, float* direction)
{
    COLI hit;
    vcpy(hit.cp, point);
    vcpy(hit.ln, direction);
    ZHM2Damage damage(ZHM2Damage::Blade, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    vcpy(damage.position, hit.cp);
    vcpy(damage.direction, hit.ln);
    float scale = m_scale;
    damage.scale = scale;
    m_owner->SendCommand(m_target, REH2_REGISTER_MESSAGE("MSG_DAMAGE", 1389), &damage);
}

bool ZHitmanActionSlash::HitLocation(float*)
{
    float from[3];
    float to[3];
    GetWeaponFromTo(from, to);
    return CheckEnemyImpact(from, to, 40.0f, static_cast<Impact>(&ZHitmanActionSlash::ImpactCallback), m_owner);
}

void ZHitmanActionSlash::GetWeaponFromTo(float* from, float* to)
{
    ZItem* item = m_owner->GetRHandItem();
    float extent[3];
    vcpy(extent, item->m_pBaseGeom->Size());
    if (extent[0] >= extent[1])
        extent[1] = 0.0f;
    else
        extent[0] = 0.0f;
    if (extent[0] >= extent[2])
        extent[2] = 0.0f;
    else
        extent[0] = 0.0f;
    if (extent[1] >= extent[2])
        extent[2] = 0.0f;
    else
        extent[1] = 0.0f;
    float matrix[9];
    float position[3];
    item->GetMainItemRootTM(matrix, position);
    vmmul(extent, matrix);
    float tip[3];
    float base[3];
    vadd(tip, position, extent);
    vsub(base, position, extent);
    vset(m_direction, 0.0f, 0.0f, 1.0f);
    vmmul(m_direction, matrix);
    vcpy(from, tip);
    vadd(to, tip, m_direction);
}

#ifdef REH2_VECTOR_SCALAR
#pragma warning(push)
#pragma warning(1:4716)
#endif
bool ZHitmanActionSlash::ImpactCallback(ZLNKWHANDS* target, const float* from, const float* to, float fraction)
{
    float point[3], direction[3];
    vpul(point, from, to, fraction);
    vsub(direction, to, from);
    LocalImpact(target, point, direction);
    m_target = target;
    Damage(point, m_direction);
}

EMPTY_ACTION_STREAMS(ZHitmanActionSlash)
#ifdef REH2_VECTOR_SCALAR
#pragma warning(pop)
#endif

ZHitmanActionStrangulate::ZHitmanActionStrangulate(unsigned int id, unsigned int mode,
    ZHITMAN2* owner, ZIKLNKOBJ* target, AnimHeader* tighten, AnimHeader* strangle, AnimHeader* miss)
    : ZHitmanBaseAction(id), m_owner(owner), m_target(target), m_strangle(strangle),
      m_tighten(tighten), m_miss(miss), m_mode(mode)
{
    m_stopped = false;
}

bool ZHitmanActionStrangulate::Execute()
{
    if (m_mode == 0)
    {
        m_link = m_owner->ActivateAnim(m_tighten, ZBoneAnim::StartNow);
        m_link->AddCallBackAlways(13.0f,
            static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        ZItem* item = m_owner->GetRHandItem();
        char* name = item && !stricmp(objectName(item->GetItemTemplate()), "CloseCombatRosary")
            ? "*Rosary*" : "*Garrote2*";
        unsigned int ref = m_owner->PlayHMSound(name);
        if (ref)
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (sound)
            {
                if (!striwcmp(m_tighten->Name, "*01"))
                    sound->m_delay = 1.6f;
                else
                    sound->m_delay = 950.0f * 0.001f;
                sound->SetPitch(-200 - (int)((g_pSysInterface->FRand(
                    REH2_SOURCE_FILE, 1544) - 0.5f) * -50.0f));
                sound->m_level = 0.5f;
            }
        }
    }
    else if (m_mode == 1)
    {
        if (TargetInFront())
        {
            m_link = m_owner->ActivateAnim(m_strangle, ZBoneAnim::StartNow);
            m_link->AddCallBackAlways((float)AnimFrameSpan(m_strangle),
                static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
            ZHITMAN2* owner = m_owner;
            owner->m_lookAround = true;
            if (owner->m_modes[0] == ZHITMAN2::FirstPerson)
                owner->RemoveAimTarget(0.0f, 0);
            static_cast<ZActor*>(m_target)->EnableMovePool(false);
            m_owner->m_flags |= MoveKillAction;
            SendActorExecuteAnimation(m_target, "Die_Carrot");
            if (m_target->IsDerivedFrom(ZActor::TypeID))
            {
                SREF ref = static_cast<ZActor*>(m_target)->PlaySoundSpeech("*DieStrangled*", SoundEvent::Strangulated);
                if (ref)
                {
                    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                    if (sound)
                        sound->m_delay = 0.25f;
                }
                PlaySwing(m_owner->PlayHMSound("*Swing*"), 1588, 350.0f * 0.001f, 50.0f);
            }
            SnapTargetToPos();
            g_pSysInput->StartGCEffect(0, 9);
            m_target->GetIKBonePos(m_target->PelvisBoneIndex(), m_pelvis);
            m_target->GetRootPoint(m_pelvis);
        }
        else
        {
            m_mode = 2;
            m_link = m_owner->ActivateAnim(m_miss, ZBoneAnim::StartNow);
            m_link->AddCallBackAlways(20.0f,
                static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
            PlaySwing(m_owner->PlayHMSound("*Swing*"), 1615, 350.0f * 0.001f, 75.0f);
        }
    }
    return true;
}

// Shared Windows target handling. The template name is provisional.
template<class Action>
struct HeldTargetAction
{
    static inline void Update(Action* action, int mask)
    {
        COLI hit;
        float pelvis[3];
        action->m_target->GetIKBonePos(action->m_target->HeadBoneIndex(), hit.lp);
        action->m_target->GetRootPoint(hit.lp);
        action->m_target->GetIKBonePos(action->m_target->PelvisBoneIndex(), pelvis);
        pelvis[2] += 50.0f;
        action->m_target->GetRootPoint(pelvis);
        vsub(hit.ln, pelvis, hit.lp);
        hit.t = 1.0f;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &hit, GT_StdObjs, mask, ZSTDOBJ::TypeID, true, false))
            action->StopTarget();
        action->m_target->GetIKBonePos(action->m_target->PelvisBoneIndex(), hit.lp);
        action->m_target->GetRootPoint(hit.lp);
        vsub(hit.ln, action->m_pelvis, hit.lp);
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &hit, GT_StdObjs, GeomCollision::Hero, ZSTDOBJ::TypeID, true, false))
        {
            g_pSysInterface->m_engine->GeomRefToPtr(hit.ColiRef);
            action->StopTarget();
        }
        vcpy(action->m_pelvis, hit.lp);
    }

    static inline void StopTarget(Action* action)
    {
        action->m_target->StopAllAnims();
        if (action->m_target->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
        {
            static_cast<ZTRACKLNKHM2*>(action->m_target)->ActivateRagdollOrAnim();
            action->m_target->Parent();
        }
        action->m_stopped = true;
    }

    static inline bool TargetInFront(Action* action)
    {
        if (!action->m_target || fast_fabs(action->m_target->GetAngleToObject(
                g_pSysInterface->m_engine->GeomPtrToRef(action->m_owner))) < 110.0f)
            return false;
        return true;
    }

    static inline void SnapTargetToPos(Action* action)
    {
        float offset[3] = {0.0f, 0.0f, -67.8f};
        float pelvis[3], origin[3];
        action->m_target->GetIKBonePos(action->m_target->PelvisBoneIndex(), pelvis);
        vcpy(origin, pelvis);
        action->m_target->GetRootPoint(origin);
        vadd(pelvis, offset);
        action->m_owner->GetRootPoint(pelvis);
        COLI hit;
        vcpy(hit.lp, origin);
        vsub(hit.ln, pelvis, origin);
        hit.m_bBothSides = false;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
                &hit, GT_StdObjs, GeomCollision::Hero, ZSTDOBJ::TypeID, true, false))
        {
            action->StopTarget();
            return;
        }
        float matrix[9], position[3];
        action->m_owner->GetRootTM(matrix, position);
        action->m_owner->GetRootPoint(offset);
        action->m_target->SetRootTM(matrix, offset);
    }
};

bool ZHitmanActionStrangulate::Update()
{
    if (m_mode == 1 && !m_stopped)
        HeldTargetAction<ZHitmanActionStrangulate>::Update(this, GeomCollision::Hero);
    return true;
}

void ZHitmanActionStrangulate::StopTarget()
{
    HeldTargetAction<ZHitmanActionStrangulate>::StopTarget(this);
}

bool ZHitmanActionStrangulate::CallBack()
{
    if (m_mode == 0)
    {
        ZItem* item = m_owner->GetRHandItem();
        m_owner->SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(item),
            REH2_REGISTER_MESSAGE("MSG_ACTIVATEPIANOWIRE", 1707), 0);
        m_owner->m_wireReady = true;
    }
    else if (m_mode == 1)
    {
        PostAction();
        m_owner->m_lookAround = false;
        SendDamageCommand();
    }
    else if (m_mode == 2)
        PostAction();
    return false;
}

void ZHitmanActionStrangulate::PostAction()
{
    m_owner->StrangulateEnd();
}

bool ZHitmanActionStrangulate::TargetInFront()
{
    return HeldTargetAction<ZHitmanActionStrangulate>::TargetInFront(this);
}

void ZHitmanActionStrangulate::SendDamageCommand()
{
    m_owner->GetRHandItem();
    ZHM2Damage damage(ZHM2Damage::Strangulation, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    m_owner->SendCommand(m_target, REH2_REGISTER_MESSAGE("MSG_DAMAGE", 1756), &damage);
    g_pSysInput->StartGCEffect(0, m_owner->m_hitEffect);
}

void ZHitmanActionStrangulate::Save(ZSaveGame& game)
{
    game << 2U;
    game << g_pSysInterface->m_engine->GeomPtrToRef(m_target);
}

void ZHitmanActionStrangulate::Load(ZLoadGame& game)
{
    unsigned int ref;
    game >> m_mode;
    game >> ref;
    m_target = static_cast<ZIKLNKOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

void ZHitmanActionStrangulate::SnapTargetToPos()
{
    HeldTargetAction<ZHitmanActionStrangulate>::SnapTargetToPos(this);
}

static void __fastcall CreateNewSuit(ZHITMAN2* owner);

static inline void SetSuitSound(ZHITMAN2* const& owner, ZGEOM* const& skin, bool checkSkin = false)
{
    if ((!checkSkin || skin) && g_pSysInterface->m_sound)
    {
        int material;
        bool clothes;
        if (!strcmp(objectName(skin), "Hitman2"))
        {
            material = g_pSysInterface->m_sound->FindMaterial("shoe");
            clothes = false;
        }
        else if (!strcmp(objectName(skin), "SoldierNinjaInside_01_HMas"))
        {
            material = g_pSysInterface->m_sound->FindMaterial("Shoe_Ninja");
            clothes = true;
        }
        else if (!strcmp(objectName(skin), "SoldierNinjaOutside_01_HMas"))
        {
            material = g_pSysInterface->m_sound->FindMaterial("Shoe_Ninja");
            clothes = true;
        }
        else
        {
            material = g_pSysInterface->m_sound->FindMaterial("shoe");
            clothes = false;
        }
        owner->SetShoeMaterial(material);
        owner->SetClothesSound(clothes);
    }
}

static inline void NotifySuitChange(int line)
{
    ZLIST* tracks = FindNamedList("TrackLinkObjects");
    if (tracks)
        tracks->SendCommandRecursive(REH2_REGISTER_MESSAGE("Hitman_ChangedClothes", line), 0, 0);
    unsigned int ref = ReadSceneCom("LevelControlCode");
    CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
    if (level)
        level->HitmanChangedClothes();
}

ZHitmanActionTakeSuit::ZHitmanActionTakeSuit(unsigned int id, ZGEOM* skin, ZLNKWHANDS* owner,
                                           AnimHeader* anim)
    : ZHitmanBaseAction(id), m_owner(static_cast<ZHITMAN2*>(owner)), m_anim(anim), m_skin(skin)
{
}

static inline void StartSuitAction(ZHITMAN2* const& owner, AnimHeader* anim)
{
    ZBoneAnim* link = owner->ActivateAnimSegment(
        anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(anim), 1.0f);
    link->AddCallBackAlways(60.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    owner->DisableControls();
}

bool ZHitmanActionTakeSuit::Execute()
{
    StartSuitAction(m_owner, m_anim);
    ZHITMAN2* owner = m_owner;
    owner->m_lookAround = true;
    if (owner->m_modes[0] == ZHITMAN2::FirstPerson)
        owner->RemoveAimTarget(0.0f, 0);
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        PlaySwing(m_owner->PlayHMSound("*Clothes_Change"), 1864, 0.2f, 50.0f);
    return true;
}

bool ZHitmanActionTakeSuit::CallBack()
{
    m_owner->m_lookAround = false;
    if (!m_skin->IsDerivedFrom(ZGROUP::TypeID))
    {
        m_owner->EnableControls();
        return false;
    }
    if (m_skin)
    {
        m_owner->SetPendingSkin(m_skin);
        CreateNewSuit(m_owner);
        NotifySuitChange(1891);
        SetSuitSound(m_owner, m_skin);
    }
    return false;
}

EMPTY_ACTION_STREAMS(ZHitmanActionTakeSuit)

ZHitmanActionChangeClothes::ZHitmanActionChangeClothes(unsigned int id, ZGEOM* bundle,
    ZGEOM* skin, ZLNKWHANDS* owner, AnimHeader* anim)
    : ZHitmanBaseAction(id), m_owner(static_cast<ZHITMAN2*>(owner)), m_anim(anim),
      m_bundle(bundle), m_skin(skin)
{
}

bool ZHitmanActionChangeClothes::Execute()
{
    StartSuitAction(m_owner, m_anim);
    m_owner->m_changingClothes = true;
    ZHITMAN2* owner = m_owner;
    owner->m_lookAround = true;
    if (owner->m_modes[0] == ZHITMAN2::FirstPerson)
        owner->RemoveAimTarget(0.0f, 0);
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
        PlaySwing(m_owner->PlayHMSound("*Clothes_Change"), 1985, 0.2f, 50.0f);
    return true;
}

bool ZHitmanActionChangeClothes::CallBack()
{
    m_owner->m_lookAround = false;
    m_owner->m_changingClothes = false;
    if (!m_bundle)
    {
        m_owner->EnableControls();
        return false;
    }
    if (!m_skin)
    {
        m_owner->EnableControls();
        return false;
    }
    if (m_bundle->IsDerivedFrom(ZGROUP::TypeID) && m_skin->IsDerivedFrom(ZGROUP::TypeID))
    {
        CreateNewSuit(m_owner);
        m_owner->SetPendingSkin(m_skin);
        SetSuitSound(m_owner, m_skin, true);
        m_bundle->MakeInactive();
        NotifySuitChange(2060);
    }
    else
        m_owner->EnableControls();
    return false;
}

EMPTY_ACTION_STREAMS(ZHitmanActionChangeClothes)

ZHitmanActionReloadItem::ZHitmanActionReloadItem(unsigned int id, ZLNKWHANDS* owner,
                                                ZIKHAND* hand, AnimHeader* anim)
    : ZActionReloadItem(id, owner, hand, anim, anim, anim, anim, 0), m_anim(anim)
{
    InitLookupTable();
}

void ZHitmanActionReloadItem::Save(ZSaveGame& game)
{
    ZActionReloadItem::Save(game);
    game.Add(&m_reload, sizeof(m_reload));
}

void ZHitmanActionReloadItem::Load(ZLoadGame& game)
{
    ZActionReloadItem::Load(game);
    game.Get(&m_reload, sizeof(m_reload));
}

bool ZHitmanActionReloadItem::Execute()
{
    if (!m_anim)
    {
        ZItemWeapon* item = static_cast<ZItemWeapon*>(m_hand->GetItem());
        if (item)
        {
            item->SetState(IS_EXTRA1, 0);
            ReloadWeapon(item);
        }
        return false;
    }
    return ZActionReloadItem::Execute();
}

inline bool ZHitmanActionReloadItem::CheckSound(int index, unsigned int& sound)
{
    unsigned char bit = static_cast<unsigned char>(1 << index);
    if (m_reload.played & bit)
        return false;
    TIMETYPE time = TIMETYPE::FromSeconds(GetStartTime() + m_reload.info.times[index]);
    if (g_pSysInterface->m_frameTime.secs <= time.secs)
        return false;
    sound = m_reload.info.sounds[index];
    m_reload.played |= bit;
    return true;
}

bool ZHitmanActionReloadItem::Update()
{
    unsigned int sound;
    if ((CheckSound(0, sound) || CheckSound(1, sound) || CheckSound(2, sound) ||
         CheckSound(3, sound) || CheckSound(4, sound)) && sound)
    {
        ZItem* item = GetHand()->GetItem();
        if (item)
            item->PlaySound(sound);
    }
    return ZActionReloadItem::Update();
}

int stricmp_void(const void* first, const void* second)
{
    return stricmp(*static_cast<const char* const*>(first), *static_cast<const char* const*>(second));
}

// The five times are seconds at 25 frames per second. The scene supplies the sound references.
HitmanReloadInfo ZHitmanActionReloadItem::m_StaticLookupTable[ReloadCount] =
{
    { "GunHardballer", { 0.40f, 0.60f, 1.48f, 1.60f, 1.60f }, "UB_Reload_Gun" },
    { "GunHardballerSilenced", { 0.40f, 0.60f, 1.48f, 1.60f, 1.60f }, "UB_Reload_Gun" },
    { "GunBeretta92", { 0.28f, 0.40f, 1.48f, 1.60f, 1.60f }, "UB_Reload_Gun" },
    { "GunBeretta92Silenced", { 0.28f, 0.40f, 1.48f, 1.60f, 1.60f }, "UB_Reload_Gun" },
    { "GunDesertEagle", { 0.48f, 1.44f, 2.00f, 1.60f, 1.60f }, "UB_Reload_DesertEagle" },
    { "GunRuger22Silenced", { 0.40f, 0.60f, 1.44f, 1.60f, 1.60f }, "UB_Reload_Gun" },
    { "GunPSM", { 0.40f, 0.60f, 1.44f, 1.60f, 1.60f }, "UB_Reload_Gun" },
    { "GunColtPython", { 0.64f, 1.60f, 1.84f, 1.88f, 1.60f }, "UB_Reload_ColtPython" },
    { "SMGMP5", { 0.44f, 1.08f, 1.64f, 1.60f, 2.08f }, "UB_Reload_Mp5" },
    { "SMGMP5SD6", { 0.44f, 0.88f, 1.52f, 1.60f, 2.08f }, "UB_Reload_Mp5" },
    { "SMGUzi", { 0.36f, 0.68f, 1.44f, 1.60f, 1.60f }, "UB_Reload_Uzi" },
    { "RifleM60", { 0.44f, 1.04f, 1.68f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleAKSU", { 0.40f, 1.08f, 1.60f, 1.60f, 1.60f }, "UB_Reload_AKSU" },
    { "RifleM4A1", { 0.36f, 1.20f, 1.72f, 1.60f, 1.60f }, "UB_Reload_a4a1" },
    { "RifleFranchiSpas12", { 0.20f, 1.20f, 0.40f, 1.60f, 1.60f }, "Ub_Reload_Shotgun" },
    { "RifleShotgun", { 0.32f, 1.08f, 1.16f, 1.84f, 1.92f }, "UB_reload_sawedoff" },
    { "GunSawnOffShotgun", { 0.32f, 1.08f, 1.16f, 1.84f, 1.92f }, "UB_reload_sawedoff" },
    { "RifleSniperR93", { 0.44f, 1.20f, 1.72f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleSniperDragunov", { 0.44f, 0.88f, 1.72f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleSniperDragunovFakeAmmo", { 0.44f, 0.88f, 1.72f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleSniperWaltherWA2000", { 0.44f, 1.20f, 1.72f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleSniperWaltherCustom", { 0.44f, 1.20f, 1.72f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleSniperBarrettM95", { 0.48f, 0.72f, 1.64f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
    { "RifleSniperCrossBow", { 0.44f, 1.20f, 1.72f, 1.60f, 1.60f }, "UB_Reload_Rifle" },
};

bool ZHitmanActionReloadItem::m_bTableInitialized = false;
HitmanReloadInfo* ZHitmanActionReloadItem::m_pLookupTable = 0;

void ZHitmanActionReloadItem::InitLookupTable()
{
    if (m_bTableInitialized)
        return;

    m_pLookupTable = m_StaticLookupTable;
    for (int i = 0; i < ReloadCount; ++i)
    {
        HitmanReloadInfo& row = m_pLookupTable[i];
        ZGROUP* group = WeaponsGroup();
        ZItemTemplateWeapon* weapon = static_cast<ZItemTemplateWeapon*>(group->FindGeom(row.weapon, 0));
        if (!weapon)
            continue;
        row.sounds[0] = weapon->GetSoundClipOut();
        row.sounds[1] = weapon->GetSoundClipIn();
        row.sounds[2] = weapon->GetSoundChamber();
        row.sounds[3] = weapon->GetSoundHammer();
        row.sounds[4] = weapon->GetSoundChamberClick();
        if (!stricmp(row.weapon, "GunColtPython"))
        {
            row.sounds[0] = weapon->GetSoundOpen();
            row.sounds[1] = weapon->GetSoundClose();
        }
        else if (!stricmp(row.weapon, "RifleFranchiSpas12"))
            row.sounds[0] = weapon->GetSoundLoad();
        else if (!stricmp(row.weapon, "RifleShotgun") || !stricmp(row.weapon, "GunSawnOffShotgun"))
        {
            row.sounds[0] = weapon->GetSoundOpen();
            row.sounds[1] = weapon->GetSoundLoad();
            row.sounds[3] = weapon->GetSoundClose();
            row.sounds[4] = weapon->GetSoundHammer();
        }
        else if (!stricmp(row.weapon, "RifleSniperR93"))
            row.sounds[0] = weapon->GetSoundLoad();
        else if (!stricmp(row.weapon, "RifleSniperCrossBow"))
            row.sounds[0] = weapon->GetSoundLoad();
    }
    qsort(m_pLookupTable, ReloadCount, sizeof(HitmanReloadInfo), stricmp_void);
    m_bTableInitialized = true;
}

const char* __fastcall ZHitmanActionReloadItem::GetAnimFor(const char* weapon)
{
    InitLookupTable();
    HitmanReloadInfo* row = static_cast<HitmanReloadInfo*>(
        bsearch(&weapon, m_pLookupTable, ReloadCount, sizeof(HitmanReloadInfo), stricmp_void));
    return row->anim;
}

AnimHeader* ZHitmanActionReloadItem::GetReloadAnim(ZItemTemplateWeapon* info)
{
    const char* weapon = objectName(info);
    memset(&m_reload, 0, sizeof(m_reload));
    m_reload.info = *static_cast<HitmanReloadInfo*>(
        bsearch(&weapon, m_pLookupTable, ReloadCount, sizeof(HitmanReloadInfo), stricmp_void));
    return m_anim;
}

ZHitmanActionPlaceItem::ZHitmanActionPlaceItem(unsigned int id, ZLNKWHANDS* owner,
    ZIKHAND* hand, AnimHeader* anim, ZItemContainer* container)
    : ZHitmanBaseAction(id), m_container(container), m_owner(owner), m_hand(hand), m_anim(anim)
{
}

EMPTY_ACTION_STREAMS(ZHitmanActionPlaceItem)

bool ZHitmanActionPlaceItem::Execute()
{
    float matrix[9], position[3], delta[3];
    if (m_container->IsDerivedFrom(ZItemContainer::TypeID))
        m_container->GetMainMatPos(matrix, position);
    else
    {
        mreset(matrix);
        position[0] = position[1] = position[2] = 0.0f;
    }
    m_container->GetRootMatPos(matrix, position);
    m_owner->GetLocalMatPos(matrix, position);
    m_hand->SetTarget(m_owner, matrix, position, 0.84f, &ZIKLNKOBJ::CallBackActionTarget);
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
    return true;
}

bool ZHitmanActionPlaceItem::CallBack()
{
    m_hand->m_target.Remove(m_owner, 0.3f, 0);
    ZItem* item = m_hand->GetItem();
    if (item)
    {
        CGuiMain* gui = GetGuiMain();
        if (gui)
            gui->ActionDroppedItem(item);
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
        if (m_container->IsDerivedFrom(ZItemContainer::TypeID))
        {
            m_hand->AttachItem(m_owner, 0);
            m_container->InsertItem(ref);
        }
        else
        {
            REFTAB* inventory;
            m_owner->SendCommand(REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST2", 2989),
                &inventory, 0);
            inventory->Remove(ref);
            m_hand->AttachItem(m_owner, 0);
            delete item;
        }
    }
    return false;
}

ZHitmanActionSedateTarget::ZHitmanActionSedateTarget(unsigned int id, ZHITMAN2* owner,
    ZLNKWHANDS* target, AnimHeader* anim, ZItemWeapon* weapon)
    : ZHitmanBaseAction(id), m_anim(anim), m_owner(owner), m_target(target), m_weapon(weapon),
      m_dose(0.0f), m_stage(0), m_link(0), m_stopped(false)
{
}

bool ZHitmanActionSedateTarget::Execute()
{
    if (m_target && TargetInFront() &&
        (m_weapon->GetProjectilesInMagazine() > 0 || g_pSysInterface->m_engine->m_bInfAmmo))
    {
        ZHITMAN2* owner = m_owner;
        owner->m_lookAround = true;
        if (owner->m_modes[0] == ZHITMAN2::FirstPerson)
            owner->RemoveAimTarget(0.0f, 0);
        static_cast<ZActor*>(m_target)->EnableMovePool(false);
        SendActorExecuteAnimation(m_target, "Chloroform");
        m_link = m_owner->ActivateAnimSegment(
            m_anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(m_anim), 1.0f);
        m_interval = (float)((AnimFrameSpan(m_anim) - 10) / 5);
        m_frame = 10.0f;
        m_link->AddCallBackAlways(m_frame, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        m_target->GetIKBonePos(m_target->PelvisBoneIndex(), m_pelvis);
        m_target->GetRootPoint(m_pelvis);
        SnapTargetToPos();
        return true;
    }
    m_owner->SedationEnd();
    PostAction();
    return false;
}

bool ZHitmanActionSedateTarget::Update()
{
    if (!m_stopped)
        HeldTargetAction<ZHitmanActionSedateTarget>::Update(this, GeomCollision::Background);
    return true;
}

void ZHitmanActionSedateTarget::StopTarget()
{
    HeldTargetAction<ZHitmanActionSedateTarget>::StopTarget(this);
}

bool ZHitmanActionSedateTarget::CallBack()
{
    unsigned int count = 0;
    ++m_stage;
    if (m_weapon)
    {
        count = g_pSysInterface->m_engine->m_bInfAmmo ? 5 : m_weapon->GetProjectilesInMagazine();
        if (count > 0 && m_owner->m_sedationHeld && m_stage < 5 &&
            static_cast<ZActor*>(m_target)->GetActorState() != ZActor::Inactive)
        {
            m_dose += 0.2f;
            m_frame = 10.0f + m_interval * m_stage;
            m_link->AddCallBackAlways(m_frame, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
            m_weapon->SetProjectilesInMagazine(count - 1);
            g_pSysInput->StartGCEffect(0, m_owner->m_punchEffect);
            return true;
        }
    }
    Release();
    m_link->m_playbackFrame = m_link->m_endFrame + 1.0f;
    PostAction();
    if (m_weapon->GetProjectilesInMagazine() > 0)
        m_weapon->SetProjectilesInMagazine(count - 1);
    return false;
}

void ZHitmanActionSedateTarget::Release()
{
    SendSedationEvent();
    m_owner->SedationEnd();
    static_cast<ZActor*>(m_target)->EnableMovePool(true);
}

void ZHitmanActionSedateTarget::PostAction()
{
    m_owner->m_lookAround = false;
    m_owner->m_fireLatched = false;
}

void ZHitmanActionSedateTarget::SendSedationEvent()
{
    ZHM2Damage damage(ZHM2Damage::Sedation, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    float scale = m_dose * 100.0f;
    damage.scale = scale;
    m_owner->SendCommand(m_target, REH2_REGISTER_MESSAGE("MSG_DAMAGE", 3185), &damage);
}

void ZHitmanActionSedateTarget::SnapTargetToPos()
{
    HeldTargetAction<ZHitmanActionSedateTarget>::SnapTargetToPos(this);
}

bool ZHitmanActionSedateTarget::TargetInFront()
{
    return HeldTargetAction<ZHitmanActionSedateTarget>::TargetInFront(this);
}

EMPTY_ACTION_STREAMS(ZHitmanActionSedateTarget)

ZHitmanActionTakePicture::ZHitmanActionTakePicture(unsigned int id, ZHITMAN2* owner, AnimHeader* anim)
    : ZHitmanBaseAction(id), m_anim(anim), m_owner(owner)
{
}

bool ZHitmanActionTakePicture::Execute()
{
    ZHITMAN2* owner = m_owner;
    ZBoneAnim* link = owner->ActivateAnimSegment(
        m_anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(m_anim), 1.0f);
    link->AddCallBackAlways(15.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    return true;
}

bool ZHitmanActionTakePicture::CallBack()
{
    REF camera = ReadSceneCom("ScopeCamera");
    m_owner->SendCommand(camera, REH2_REGISTER_MESSAGE("UsePolaroid", 3288), 0);
    m_owner->SendCommand(camera, REH2_REGISTER_MESSAGE("coolioIN", 3289), 0);
    m_owner->m_fireLatched = false;
    return false;
}

EMPTY_ACTION_STREAMS(ZHitmanActionTakePicture)

ZHitmanActionTriggerRemoteBomb::ZHitmanActionTriggerRemoteBomb(unsigned int id,
    ZHITMAN2* owner, ZGEOM* bomb, AnimHeader* anim)
    : ZHitmanBaseAction(id), m_bomb(bomb), m_owner(owner), m_anim(anim)
{
    m_activate = REH2_REGISTER_MESSAGE("MSG_ACTIVATEEXPLOSIVE", 3318);
}

bool ZHitmanActionTriggerRemoteBomb::Execute()
{
    ZBoneAnim* link = m_owner->ActivateAnimSegment(
        m_anim, ZBoneAnim::StartNow, (float)m_anim->AnimStart, (float)m_anim->AnimEnd, 1.0f);
    link->AddCallBackAlways(15.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    return true;
}

bool ZHitmanActionTriggerRemoteBomb::CallBack()
{
    if (m_bomb)
    {
        char* event = "MSG_ActivateBomb";
        m_owner->SendCommand(m_bomb, REH2_REGISTER_MESSAGE("ScriptEvent", 3336), &event);
        m_owner->SendCommandRecursive(g_pSysInterface->m_engine->GeomPtrToRef(m_bomb), m_activate, 0);
        m_owner->m_fireLatched = false;
    }
    return false;
}

EMPTY_ACTION_STREAMS(ZHitmanActionTriggerRemoteBomb)

ZHitmanActionPickLock::ZHitmanActionPickLock(unsigned int id, ZHITMAN2* owner,
                                             ZGEOM* lock, AnimHeader* anim, int mode)
    : ZHitmanBaseAction(id), m_anim(anim), m_owner(owner), m_lock(lock)
{
    m_mode = mode;
}

bool ZHitmanActionPickLock::Execute()
{
    m_owner->m_cameraToggleBlocked = true;
    m_owner->m_lockAction = this;
    m_link = m_owner->ActivateAnimSegment(
        m_anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(m_anim), 1.0f);
    m_link->AddCallBackAlways(m_anim->AnimEnd - 1.0f,
        static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    m_owner->SendCommand(m_lock, REH2_REGISTER_MESSAGE("MSG_PICKLOCKSTART", 3383), 0);
    return true;
}

bool ZHitmanActionPickLock::CallBack()
{
    if (m_mode == 1)
    {
        SendPickLockRequest();
        if (m_owner->m_finishLock)
            m_owner->m_lockMode = 2;
        else
            m_owner->m_lockMode = 1;
    }
    else
        PostAction();
    return false;
}

void ZHitmanActionPickLock::PostAction()
{
    m_owner->PickLockEnd();
    m_owner->m_lockMode = 0;
    m_owner->m_cameraToggleBlocked = false;
    m_owner->m_lookAround = false;
    m_owner->m_lockAction = 0;
    m_owner->SendCommand(m_lock, REH2_REGISTER_MESSAGE("MSG_PICKLOCKPROGESSRESET", 3416), 0);
}

void ZHitmanActionPickLock::SendPickLockRequest()
{
    DoorPickRequest request;
    request.actorRef = g_pSysInterface->m_engine->GeomPtrToRef(m_owner);
    request.advance = true;
    m_owner->SendCommand(m_lock, REH2_REGISTER_MESSAGE("MSG_PICKLOCKREQUEST", 3425), &request);
    g_pSysInput->StartGCEffect(0, m_owner->m_punchEffect);
}

EMPTY_ACTION_STREAMS(ZHitmanActionPickLock)

ZHitmanActionGeneric::ZHitmanActionGeneric(unsigned int id, ZLNKWHANDS* owner,
    AnimHeader* anim, float frame, const char* message, ZGEOM* target, bool flag)
    : ZHitmanBaseAction(id), m_anim(anim), m_owner(owner), m_frame(frame),
      m_message(message), m_target(target), m_flag(flag)
{
}

bool ZHitmanActionGeneric::Execute()
{
    if (m_owner->IsDerivedFrom(ZHITMAN2::TypeID))
    {
        ZItem* item = m_owner->GetRHandItem();
        if (item)
        {
            ZItemTemplate* info = item->GetItemTemplate();
            if (info && !strcmp(objectName(info), "CloseCombatChloroform") && m_owner->CheckActionQueue(HandAction::DropRight))
                return false;
        }
    }
    ZBoneAnim* link = m_owner->ActivateAnimSegment(
        m_anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(m_anim), 1.0f);
    if (m_target)
    {
        link->AddCallBackAlways(m_frame, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        return true;
    }
    return false;
}

bool ZHitmanActionGeneric::CallBack()
{
    if (m_message)
        m_owner->SendCommand(m_target, REH2_REGISTER_MESSAGE(m_message, 3493), 0);
    return false;
}

EMPTY_ACTION_STREAMS(ZHitmanActionGeneric)

ZHitmanActionBite::ZHitmanActionBite(unsigned int id, ZLNKWHANDS* owner, AnimHeader* anim,
                                     float frame, float damage)
    : ZHitmanBaseAction(id), m_owner(owner), m_anim(anim), m_damage(damage), m_frame(frame)
{
}

bool ZHitmanActionBite::Execute()
{
    ZBoneAnim* track = m_owner->ActivateAnimSegment(
        m_anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(m_anim), 1.0f);
    track->AddCallBackAlways(m_frame, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    return true;
}

bool ZHitmanActionBite::CallBack()
{
    float matrix[9], position[3], size[3];
    m_owner->GetIKBoneMatPos(m_owner->HeadBoneIndex(), matrix, position);
    m_owner->GetRootMatPos(matrix, position);
    vset(size, 50.0f, 50.0f, 50.0f);
    ZBaseGeom* geoms[128];
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        geoms, geoms + 128, GT_Groups, matrix, position, size, GeomCollision::Shot, false, true, true);
    for (unsigned int i = 0; i != count; ++i)
    {
        ZGEOM* group = geoms[i]->m_pExtraGeom;
        if (group->m_classInfo->Type() & GeomType::Group)
        {
            const ZBaseGeom* geom = group->m_pBaseGeom;
            while (geom)
            {
                ZGEOM* target = geom->m_pExtraGeom;
                if (target != m_owner && target->IsDerivedFrom(ZIKLNKOBJ::TypeID))
                    SendDamage(target, position);
                group->RecurGetNext(&geom);
            }
        }
    }
    return false;
}

void ZHitmanActionBite::SendDamage(ZGEOM* target, float* point)
{
    ZHM2Damage damage(ZHM2Damage::Punch, g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
    vcpy(damage.position, point);
    float scale = m_damage;
    damage.scale = scale;
    target->SendCommand(REH2_REGISTER_MESSAGE("MSG_DAMAGE", 3569), &damage, 0);
}

EMPTY_ACTION_STREAMS(ZHitmanActionBite)

ZHitmanActionRetrieveSniper::ZHitmanActionRetrieveSniper(unsigned int id, ZLNKWHANDS* owner,
    AnimHeader* anim, ZItem* item, ZItemContainer* container, int mode)
    : ZHitmanBaseAction(id), m_item(item), m_container(container), m_owner(owner), m_anim(anim),
      m_mode(mode)
{
    m_state = 0;
}

bool ZHitmanActionRetrieveSniper::Execute()
{
    m_owner->DisableControls();
    if (m_mode == 1)
        PlaceSuitcase();
    else
    {
        if (!m_container->IsDerivedFrom(ZItemContainer::TypeID))
            return false;
        if (m_owner->GetRHandItem() == m_container)
            m_owner->AttachRHandItem(0);
        else
            m_owner->AttachLHandItem(0);
        ZGROUP* parent = m_owner->m_pBaseGeom->GetOwner(true);
        m_container->SetItemOwner(0, parent, true);
        float position[3] = {0.0f, 50.0f, -75.0f};
        m_owner->GetRootPoint(position);
        m_container->SetRootPos(position);
        unsigned int material = m_container->GetItemTemplate()->GetMaterial();
        ZEventBase* body = m_container->AddEventRunTime("ZGEOM_QRigidBody", 1);
        if (body)
        {
            REH2_ACTIVATE_ITEM_BODY(body, material, 3636);
        }
    }
    if (m_mode == 1)
    {
        ZBoneAnim* track = m_owner->ActivateAnimSegment(m_anim, ZBoneAnim::StartNow, 0.0f, 31.0f, 1.0f);
        track->AddCallBackAlways(14.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        track->AddCallBackAlways(31.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    }
    else
    {
        ZBoneAnim* track = m_owner->ActivateAnimSegment(
            m_anim, ZBoneAnim::StartNow, 0.0f, (float)AnimFrameSpan(m_anim), 1.0f);
        track->AddCallBackAlways(10.0f, static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        track->AddCallBackAlways((float)AnimFrameSpan(m_anim),
            static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    }
    return true;
}

bool ZHitmanActionRetrieveSniper::CallBack()
{
    if (m_state++ < 1)
    {
        if (m_mode == 1)
            PackSniper();
        else if (m_mode == 0)
            UnpackSniper();
        return true;
    }
    PostAction();
    return false;
}

void ZHitmanActionRetrieveSniper::PackSniper()
{
    m_owner->ForceRHandItem(0, true);
    m_container->InsertItem(g_pSysInterface->m_engine->GeomPtrToRef(m_item));
    m_item->SetItemOwner(0, m_container, true);
    m_item->SetState(IS_HIDE, 0);
    m_container->FreeEvent("QRigidBody");
    m_container->SetItemOwner(g_pSysInterface->m_engine->GeomPtrToRef(m_owner), 0, true);
    m_owner->AttachRHandItem(g_pSysInterface->m_engine->GeomPtrToRef(m_container));
}

void ZHitmanActionRetrieveSniper::UnpackSniper()
{
    m_container->RemoveItem(g_pSysInterface->m_engine->GeomPtrToRef(m_item));
    m_owner->AttachRHandItem(g_pSysInterface->m_engine->GeomPtrToRef(m_item));
    m_item->SetState(IS_NORMAL, 0);
}

void ZHitmanActionRetrieveSniper::PlaceSuitcase()
{
    float position[3] = {0.0f, 0.0f, -75.0f};
    m_owner->GetRootPoint(position);
    m_container->SetRootPos(position);
}

void ZHitmanActionRetrieveSniper::PostAction()
{
    m_owner->EnableControls();
}

EMPTY_ACTION_STREAMS(ZHitmanActionRetrieveSniper)

ZHitmanActionDestroyItem::ZHitmanActionDestroyItem(unsigned int id, ZLNKWHANDS* owner, ZItem* item)
    : ZHitmanBaseAction(id), m_item(item), m_owner(owner)
{
}

bool ZHitmanActionDestroyItem::Execute()
{
    ZItem* right = m_owner->GetRHandItem();
    ZItem* left = m_owner->GetLHandItem();
    if (right == m_item)
        m_owner->ForceRHandItem(0, true);
    else if (left == m_item)
        m_owner->ForceLHandItem(0, true);
    m_item->SetItemOwner(0, g_pSysInterface->m_engine->m_pRoot, true);
    delete m_item;
    return false;
}

ZHitmanActionUpdateWeaponInfo::ZHitmanActionUpdateWeaponInfo(unsigned int id)
    : ZHitmanBaseAction(id)
{
}

bool ZHitmanActionUpdateWeaponInfo::Execute()
{
    ZHITMAN2* owner = GetHitmanGround();
    owner->InvalidateAmmoCount();
    owner->UpdateWeaponInfo(owner->GetRHandItem());
    return false;
}

ZHitmanActionGuiAddItemInHands::ZHitmanActionGuiAddItemInHands(unsigned int id, ZHITMAN2* owner, ZItem* item)
    : ZHitmanBaseAction(id), m_item(item), m_owner(owner)
{
}

bool ZHitmanActionGuiAddItemInHands::Execute()
{
    ZGEOM* osd = GetActionOSD();
    if (osd && m_owner->GetRHandItem() == m_item)
    {
        CGuiMain* gui = FindGuiMain(osd);
        if (gui)
            gui->ActionRightHandItem(m_item);
    }
    return false;
}

ZHitmanActionGuiAddItemInInventory::ZHitmanActionGuiAddItemInInventory(unsigned int id, ZItem* item)
    : ZHitmanBaseAction(id), m_item(item)
{
}

bool ZHitmanActionGuiAddItemInInventory::Execute()
{
    CGuiMain* gui = GetGuiMain();
    if (gui)
        gui->ActionInventoryItem(m_item);
    return false;
}

ZHitmanActionGuiDropItem::ZHitmanActionGuiDropItem(unsigned int id, ZItem* item)
    : ZHitmanBaseAction(id), m_item(item)
{
}

bool ZHitmanActionGuiDropItem::Execute()
{
    CGuiMain* gui = FindGuiMain(GetActionOSD());
    if (gui)
        gui->ActionDroppedItem(m_item);
    return false;
}

static void __fastcall CreateNewSuit(ZHITMAN2* owner)
{
    float matrix[9], position[3];
    owner->GetRootTM(matrix, position);
    ZGEOM* model = owner->m_currentSkin;
    REF modelRef = g_pSysInterface->m_engine->GeomPtrToRef(model);
    CClothBundleControl* control = CClothBundleControl::Current();
    ZGEOM* bundle = control->CreateBundle(matrix, position, modelRef);
    if (bundle)
    {
        bundle->SetRootTM(matrix, position);
        CClothBundle::ActivateBundle(bundle);
        vcpy(position, bundle->m_pBaseGeom->Cen());
        bundle->GetRootPoint(position);
        CClothBundle* event = static_cast<CClothBundle*>(bundle->FindEvent("ClothBundle"));
        if (event)
            event->InitData(g_pSysInterface->m_engine->GeomPtrToRef(model));
    }
}

static void __fastcall SendActorExecuteAnimation(ZGEOM* target, char* animation)
{
    target->SendCommand(REH2_REGISTER_MESSAGE("Msg_StartAnimation", 3977), animation, 0);
}

ZHitmanActionChargeHit::ZHitmanActionChargeHit(unsigned int id, ZHITMAN2* owner,
    AnimHeader* tighten, AnimHeader* swing, AnimHeader* miss)
    : ZHitmanBaseAction(id), m_owner(owner), m_tighten(tighten), m_swing(swing),
      m_miss(miss), m_hit(false)
{
    m_target = 0;
    m_link = 0;
}

bool ZHitmanActionChargeHit::Execute()
{
    m_link = m_owner->ActivateAnim(m_tighten, ZBoneAnim::StartNow | ZBoneAnim::Loop);
    m_link->AddCallBackAlways(13.0f,
        static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    return true;
}

ZHitmanActionChargeHit::~ZHitmanActionChargeHit()
{
    PlaySwing(m_owner->PlayHMSound("*Swing*"), 4065);
    m_owner->ChargeHitEnd();
}

int ZHitmanActionChargeHit::GetDamageType() const
{
    return ZHM2Damage::ChargeHit;
}

bool ZHitmanActionChargeHit::CallBack()
{
    if (!m_link || m_link->m_activeBones == ZBoneAnim::Finished)
        return false;
    if (m_hit)
    {
        m_owner->GetRHandItem();
        ZHM2Damage damage(GetDamageType(), g_pSysInterface->m_engine->GeomPtrToRef(m_owner));
        vpul(damage.position, m_from, m_to, m_impactFraction);
        vsub(damage.direction, m_to, m_from);
        vnorm(damage.direction);
        m_target->GetLocalPoint(damage.position);
        m_target->GetLocalVect(damage.direction);
        m_owner->SendCommand(m_target, REH2_REGISTER_MESSAGE("MSG_DAMAGE", 4086), &damage);
        return false;
    }
    if (m_owner->m_fireHeld)
    {
        m_link->AddCallBackAlways(m_link->m_playbackFrame + 0.001f,
            static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
        if (m_link->m_frames - 1 < m_link->m_sampleFrame)
            m_link->m_sampleFrame = (float)(m_link->m_frames - 1);
        return true;
    }
    OnReleaseChargeHit();
    float from[3];
    float to[3];
    float size = 40.0f;
    GetHitFromToSize(from, to, &size);
    AdjustForStatus(from, to, &size);
    m_owner->GetRootPoint(from);
    m_owner->GetRootPoint(to);
    m_impactFraction = 1.0f;
    if (!CheckEnemyImpact(from, to, size, static_cast<Impact>(&ZHitmanActionChargeHit::ImpactCallBack), m_owner))
    {
        m_owner->ActivateAnim(GetChargeHitMiss(), ZBoneAnim::StartNow);
        return false;
    }
    m_link = m_owner->ActivateAnim(GetChargeHitAnim(), ZBoneAnim::StartNow);
    float frame = CalcImpactFrame();
    m_link->AddCallBackAlways(frame,
        static_cast<ZLNKOBJ::BoneAnimCallBack>(&ZIKLNKOBJ::CallBackActionBone), 0);
    m_owner->m_flags |= MoveKillAction;
    m_hit = true;
    vcpy(m_from, from);
    vcpy(m_to, to);
    return true;
}

bool ZHitmanActionChargeHit::ImpactCallBack(ZLNKWHANDS* target, const float*, const float*, float t)
{
    if (m_impactFraction > t)
    {
        m_impactFraction = t;
        m_target = target;
        if (GetActionId() == HitmanAction::ChargeHit)
            PlaySound(target, "*Stab*", 200.0f, 50.0f);
        PlaySound(target, "*Punch*", 200.0f, 50.0f);
    }
    return true;
}

void ZHitmanActionChargeHit::AdjustForStatus(float* from, float* to, float*)
{
    if (m_owner->QuietDoorFlags())
    {
        from[1] -= 65.0f;
        to[1] -= 65.0f;
    }
    else if (m_owner->HasRunFlag())
    {
        from[2] -= 40.0f;
        to[2] -= 40.0f;
    }
}

void ZHitmanActionChargeHit::PlaySound(ZLNKWHANDS* target, char* name, float delay, float pitch)
{
    PlayActionSound(target, name, delay, pitch, 4206);
}

EMPTY_ACTION_STREAMS(ZHitmanActionChargeHit)

ZHitmanActionChargeHitAxe::ZHitmanActionChargeHitAxe(unsigned int id, ZHITMAN2* owner,
    AnimHeader* tighten, AnimHeader* swing, AnimHeader* miss)
    : ZHitmanActionChargeHit(id, owner, tighten, swing, miss)
{
}

float ZHitmanActionChargeHitAxe::CalcImpactFrame() const
{
    return m_impactFraction * 2.0f + 4.0f;
}

void ZHitmanActionChargeHitAxe::GetHitFromToSize(float* from, float* to, float* size) const
{
    vset(from, -18.0f, 195.0f, -72.0f);
    vset(to, 34.0f, 15.0f, -103.0f);
    *size = 40.0f;
}

ZHitmanActionChargeHitClub::ZHitmanActionChargeHitClub(unsigned int id, ZHITMAN2* owner,
    AnimHeader* tighten, AnimHeader* swing, AnimHeader* miss)
    : ZHitmanActionChargeHit(id, owner, tighten, swing, miss)
{
}

float ZHitmanActionChargeHitClub::CalcImpactFrame() const
{
    return m_impactFraction * 4.0f + 6.0f;
}

void ZHitmanActionChargeHitClub::GetHitFromToSize(float* from, float* to, float* size) const
{
    vset(from, -38.0f, 120.0f, -72.0f);
    vset(to, 34.0f, 80.0f, -103.0f);
    *size = 40.0f;
}

int ZHitmanActionChargeHitClub::GetDamageType() const
{
    return ZHM2Damage::ChargeClub;
}

ZHitmanBaseAction::ZHitmanBaseAction(unsigned int id)
    : ZLnkAction(id)
{
}

inline bool ZHitmanBaseAction::TestImpactCallBack(ZActor* target, const float* from, const float* to, float fraction)
{
    static_cast<char*>(target->CalcTotalName(true));
    // SLUS prepares the vectors and matrix without submitting a draw.
    const float size[3] = { 10.0f, 10.0f, 10.0f };
    float point[3], matrix[9];
    vpul(point, from, to, fraction);
    mreset(matrix);
    return true;
}

bool ZHitmanBaseAction::CheckEnemyImpact(const float* from, const float* to, float radius,
                                         Impact callback, const ZLNKWHANDS* owner)
{
    float center[3], delta[3], matrix[9], boxSize[3], lineSize[3];
    vsub(delta, to, from);
    vscalar(center, delta, 0.5f);
    createmat(matrix, center, 0);
    vset(boxSize, radius, radius, vlen(center));
    vadd(center, from);
    ZActor* actors[256];
    unsigned int count = GetListOfActorsWithinBox(actors, actors + 256, matrix, center, boxSize, owner);
    vset(lineSize, radius, 0.0f, radius);
    bool hit = false;
    for (unsigned int i = 0; i != count; ++i)
    {
        float localPoint[3];
        float localDelta[3];
        vcpy(localPoint, from);
        vcpy(localDelta, delta);
        actors[i]->GetLocalPoint(localPoint);
        actors[i]->GetLocalVect(localDelta);
        float fraction = 1.0f;
        if (actors[i]->CheckLineCollision(&fraction, localPoint, localDelta, lineSize))
        {
            hit = true;
            float contact[3];
            vaddscalar(contact, from, delta, fraction);
            if (!(this->*callback)(actors[i], from, to, fraction))
                return true;
        }
    }
    return hit;
}

unsigned int ZHitmanBaseAction::GetListOfActorsWithinBox(ZActor** begin, ZActor** end,
    const float* matrix, const float* center, const float* size, const ZLNKWHANDS* owner) const
{
    unsigned int count = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
        reinterpret_cast<ZBaseGeom**>(begin), reinterpret_cast<ZBaseGeom**>(end), GT_StdObjs,
        matrix, center, size, GeomCollision::Shot, false, true, true);
    ZActor** output = begin;
    unsigned int result = 0;
    for (unsigned int i = 0; i != count; ++i)
    {
        ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(*begin++);
        if (geom->IsDerivedFrom(ZLNKWHANDS::TypeID))
        {
            ZActor* actor = static_cast<ZActor*>(geom->m_pExtraGeom);
            if (actor != owner)
            {
                ++result;
                *output++ = actor;
            }
        }
    }
    return result;
}

#undef EMPTY_ACTION_STREAMS
