#pragma auto_inline(off)
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\_HM2_interfaces\\tracklnk_hm2_if.cpp"

#include "engine/geomsbase/zlight.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/zstring.h"
#pragma auto_inline(on)

#define REH2_INLINE_TIME_CONVERSION
#include "engine/ScriptInterfaces/geometry_factory.h"
#include "tracklnk_hm2_if.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/ScriptInterfaces/script_string_result.h"
#include "engine/pathfinder/zpathfinder3.h"
#include "hitman2/characters/tracklnk_hm2.h"
#include "hitman2/characters/difficulty.h"
#include "engine/ScriptInterfaces/animation_calls.h"
#include "hitman2/characters/hm2weapons.h"
#include "hitman2/characters/hitmanground.h"
#include "hitman2/characters/fuzzystate.h"
#include "engine/eventsbase/visibilitymessages.h"
#include "engine/geomsbase/zboneparticle.h"
#include "engine/enginedata/ListUser.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/geomsbase/zlist_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/geomsbase/zprojectmarks.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/helprequest.h"
#include "engine/geomsextend/itemvelocity.h"
#include "engine/dynamics/rigidbody_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zbasegeom_prim.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"

#include "hitman2/characters/levelcontrol.h"
#include "engine/timetype_math.inl"
#include "hitman2/characters/actorfuzzystate.inl"
#include "engine/geomsextend/itemgroups_inline.h"

// The empty-queue push calls this specialization out of line.
template void __fastcall zstd::push_heap(PState**, PState**, compare_pri);

// Keep registration and construction at explicit inlining only. The
// fuzzy operations later in this unit use VC6 automatic inlining.
#pragma auto_inline(off)
DEFINE_CALL_TABLE(ZTrackLnkHM2If, 90)

ZTrackLnkHM2If::ZTrackLnkHM2If(ZTRACKLNKHM2* object)
    : ZActorIf(object), trackLink(object)
{
    incMapCount();
}

ZTrackLnkHM2If::~ZTrackLnkHM2If() {}

DEFINE_GEOMETRY_SERIALIZATION(ZTrackLnkHM2If, ZActorIf, ZTRACKLNKHM2, trackLink)

void ZTrackLnkHM2If::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZActorIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

DEFINE_COUNTED_GEOMETRY_FACTORY(ZTrackLnkHM2If, ZTRACKLNKHM2)

DEFINE_INSTANCE_METHODS(ZTrackLnkHM2If)

void ZTrackLnkHM2If::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(SetWeaponTemplate, "SetWeapon", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetWeaponType, "GetWeaponType", "Int type", "SceneRef ref");
    REGISTER_SCRIPT_CALL(PullWeapon, "PullWeapon", "", "");
    REGISTER_SCRIPT_CALL(HolsterWeapon, "HolsterWeapon", "", "");
    REGISTER_SCRIPT_CALL(AimWeaponAtPos, "AimWeaponAtPos", "", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(AimWeaponAtGeom, "AimWeaponAtGeom", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsAimInPosition, "IsAimInPosition", "Int a", "");
    REGISTER_SCRIPT_CALL(FreezeAim, "FreezeAim", "", "");
    REGISTER_SCRIPT_CALL(FireWeapon, "FireWeapon", "", "");
    REGISTER_SCRIPT_CALL(StopWeaponFire, "StopWeaponFire", "", "");
    REGISTER_SCRIPT_CALL(CheckFireTarget, "CheckFireTarget", "Int a", "");
    REGISTER_SCRIPT_CALL(SetHM2WeaponPrecision, "SetHM2WeaponPrecision", "", "Float precision");
    REGISTER_SCRIPT_CALL(CalcWeaponPrecision, "CalcWeaponPrecision", "", "");
    REGISTER_SCRIPT_CALL(IsAimingAtTarget, "IsAimingAtTarget", "Int bResult", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetHitmanFuzzyState, "GetHitmanFuzzyState",
        "Float value1, Float value2, Float value3, Float value4, Float value5, Float value6", "");
    REGISTER_SCRIPT_CALL(SetFuzzyMode, "SetFuzzyMode", "", "Int mode");
    REGISTER_SCRIPT_CALL(EvaluateFuzzy, "EvaluateFuzzy",
        "Int state, Float value1, Float value2, Float value3, Float value4, Float value5, Float value6",
        "Int state, Float value1, Float value2, Float value3, Float value4, Float value5, Float value6, Float value7, Float value8");
    REGISTER_SCRIPT_CALL(PushGoal, "PushGoal", "Int bChanged", "Int iPriority, Int iStateNum, SceneRef ref");
    REGISTER_SCRIPT_CALL(TopGoal, "TopGoal", "Int iPriority, Int iStateNum, Int rGeom", "");
    REGISTER_SCRIPT_CALL(PopGoal, "PopGoal", "", "");
    REGISTER_SCRIPT_CALL(PrintQueue, "PrintQueue", "", "");
    REGISTER_SCRIPT_CALL(EraseGoal, "EraseGoal", "", "Int goal");
    REGISTER_SCRIPT_CALL(CastIntToSceneRef, "CastIntToSceneRef", "SceneRef result", "Int iGeom");
    REGISTER_SCRIPT_CALL(NoMoreGoals, "NoMoreGoals", "Int a", "");
    REGISTER_SCRIPT_CALL(SlipRightHandItem, "SlipRightHandItem", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(SlipLeftHandItem, "SlipLeftHandItem", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(BroadcastHelpRequest, "BroadcastHelpRequest",
        "", "Float x, Float y, Float z, Int type, String szThreatSuit, SceneRef ref");
    REGISTER_SCRIPT_CALL(BroadcastHelpRequestRanged, "BroadcastHelpRequestRanged",
        "", "Float x, Float y, Float z, Int type, String suit, SceneRef target, Float range");
    REGISTER_SCRIPT_CALL(SendHelpRequest, "SendHelpRequest",
        "", "SceneRef recipient, Float x, Float y, Float z, Int type, String suit, SceneRef target");
    REGISTER_SCRIPT_CALL(SetVisRange, "SetVisRange", "", "Float range, Float speed");
    REGISTER_SCRIPT_CALL(SetWeaponPrecision, "SetWeaponPrecision", "", "Float precision");
    REGISTER_SCRIPT_CALL(IsObjectVisible, "IsObjectVisible", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(EnablePickupClothes, "EnablePickupClothes", "", "");
    REGISTER_SCRIPT_CALL(DisablePickupClothes, "DisablePickupClothes", "", "");
    REGISTER_SCRIPT_CALL(GetOriginalSuit, "GetOriginalSuit", "String s", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsWearingClothes, "IsWearingClothes", "Int result", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(CreateItem, "CreateItem", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(ActivateRagdoll, "ActivateRagdoll", "", "");
    REGISTER_SCRIPT_CALL(DeactivateRagdoll, "DeactivateRagdoll", "", "");
    REGISTER_SCRIPT_CALL(EnableDrag, "EnableDrag", "", "");
    REGISTER_SCRIPT_CALL(DisableDrag, "DisableDrag", "", "");
    REGISTER_SCRIPT_CALL(ShootIntoGroundForced, "ShootIntoGroundForced", "", "");
    REGISTER_SCRIPT_CALL(PFCheckPosition, "PFCheckPosition", "Int result", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(PFCheckLine, "PFCheckLine",
        "Int result", "Float startX, Float startY, Float startZ, Float endX, Float endY, Float endZ");
    REGISTER_SCRIPT_CALL(MovePointTowardsActor, "MovePointTowardsActor",
        "Float x, Float y, Float z", "Float x, Float y, Float z, Float distance");
    REGISTER_SCRIPT_CALL(IsOnBack, "IsOnBack", "Int bUp", "");
    REGISTER_SCRIPT_CALL(PlaySound, "PlaySound", "SoundRef result", "SoundSetRef soundSet, String soundName");
    REGISTER_SCRIPT_CALL(Bite, "Bite", "", "String BiteAnimName, Float fCallbackFrame, Float fDamage");
    REGISTER_SCRIPT_CALL(Punch, "Punch", "", "");
    REGISTER_SCRIPT_CALL(Slash, "Slash",
        "Int iAnimID", "AnimHandle animation, Float fCallbackFrame, Float fDamage");
    REGISTER_SCRIPT_CALL(SlashFromTo, "SlashFromTo",
        "Int iAnimID", "AnimHandle animation, Float fCallbackFrame, Float fCallbackFrameTo, Float fDamage");
    REGISTER_SCRIPT_CALL(GetClosestCover, "GetClosestCover", "SceneRef result", "SceneRef target, Int check");
    REGISTER_SCRIPT_CALL(GetClosestCoverDist, "GetClosestCoverDist",
        "SceneRef result", "SceneRef target, Float distance, Int check");
    REGISTER_SCRIPT_CALL(GetClosestCoverPos, "GetClosestCoverPos",
        "SceneRef result", "Float x, Float y, Float z, Float distance");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetClosestCoverDistPos, "GetClosestCoverDistPos",
        "SceneRef result", "Float x, Float y, Float z, Float distance, Int check");
    REGISTER_SCRIPT_CALL(GetCoverPointType, "GetCoverPointType", "Int type", "SceneRef ref");
    REGISTER_SCRIPT_CALL(ReleaseCoverPoint, "ReleaseCoverPoint", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(CoverPointsExist, "CoverPointsExist", "Int a", "");
    REGISTER_SCRIPT_CALL(IsCoverValid, "IsCoverValid", "Int r", "SceneRef cover, SceneRef target");
    REGISTER_SCRIPT_CALL(SetHeightPenalty, "SetHeightPenalty", "", "SceneRef ref, Float penalty, Float height");
    REGISTER_SCRIPT_CALL(GetClosestAlarmPoint, "GetClosestAlarmPoint", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(ReleaseAlarmPoint, "ReleaseAlarmPoint", "", "SceneRef ref");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetAlarmPointType, "GetAlarmPointType", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(Breathe, "Breathe", "", "");
    REGISTER_SCRIPT_CALL(SetBloodAmount, "SetBloodAmount", "", "Float a");
    REGISTER_SCRIPT_CALL(LockUBAnim, "LockUBAnim", "", "Int a");
    REGISTER_SCRIPT_CALL(SetUBAnim, "SetUBAnim", "", "AnimHandle animation, Int enabled");
    REGISTER_SCRIPT_CALL(MakeActorVisible, "MakeActorVisible", "", "");
    REGISTER_SCRIPT_CALL(MakeActorInvisible, "MakeActorInvisible", "", "");
    REGISTER_SCRIPT_CALL(FreezeActor, "FreezeActor", "", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(UnfreezeActor, "UnfreezeActor", "", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(IsBodyReported, "IsBodyReported", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetBodyUnconscious, "SetBodyUnconscious", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsBodyUnconscious, "IsBodyUnconscious", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsClearAtTarget, "IsClearAtTarget", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(IsThereAnything, "IsThereAnything", "Int result", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(IsVisibleInCamera, "IsVisibleInCamera", "Int result", "");
    REGISTER_SCRIPT_CALL(MayCarryWeapon, "MayCarryWeapon", "Int result", "");
    REGISTER_SCRIPT_CALL(IsWeaponAllowed, "IsWeaponAllowed", "Int result", "");
    REGISTER_SCRIPT_CALL(IsHitmanOnLadder, "IsHitmanOnLadder", "Int result", "");
    REGISTER_SCRIPT_CALL(GetCirclePos, "GetCirclePos",
        "Float x, Float y, Float z", "Float centerX, Float centerY, Float centerZ, Float radius, Float angle");
    REGISTER_SCRIPT_CALL(SetActorDead, "SetActorDead", "", "");
    REGISTER_SCRIPT_CALL(AllowDisable, "AllowDisable", "", "Int allow");
    REGISTER_SCRIPT_CALL(CheckPointNinjaHelper, "CheckPointNinjaHelper", "Int result", "Int index, Int value");
    REGISTER_SCRIPT_CALL(IsDragEnabled, "IsDragEnabled", "Int result", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(DetachWeaponsFromLightList, "DetachWeaponsFromLightList", "", "");
    REGISTER_SCRIPT_CALL(AutoAimRemoveAsTarget, "AutoAimRemoveAsTarget", "", "");
    REGISTER_SCRIPT_CALL(CreateBloodStain, "CreateBloodStain", "", "");

    methods.registerCalls = false;
    ZActorIf::addMethodDefinitions(methods);
}

#pragma auto_inline(on)

DEFINE_DERIVED_DISPATCH(ZTrackLnkHM2If, ZActorIf)

void ZTrackLnkHM2If::IsBodyReported(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZTRACKLNKHM2* target = static_cast<ZTRACKLNKHM2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (target && target->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
    {
        if (!target->m_bodyReported)
        {
            target->m_bodyReported = true;
            (*args.output)[0] = 0;
        }
        else
            (*args.output)[0] = 1;
    }
    else
        (*args.output)[0] = 0;
}

void ZTrackLnkHM2If::SetBodyUnconscious(OpaqueCallParameters_t& args)
{
    if ((int)(*args.input)[0])
        trackLink->m_bodyUnconscious = true;
    else
        trackLink->m_bodyUnconscious = false;
}

void ZTrackLnkHM2If::IsBodyUnconscious(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZTRACKLNKHM2* target = static_cast<ZTRACKLNKHM2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (target && target->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
        (*args.output)[0] = (int)target->m_bodyUnconscious;
    else
        (*args.output)[0] = 0;
}

void ZTrackLnkHM2If::Breathe(OpaqueCallParameters_t&)
{
    if (trackLink->m_pBaseGeom->Control() & BaseGeomControl::InDrawSet)
    {
        ZBreath* breath = ReadSceneGeom<ZBreath>("rBreath");
        if (breath)
            breath->AddBreath(trackLink);
    }
}

void ZTrackLnkHM2If::GetWeaponType(OpaqueCallParameters_t& args)
{
    int ref = ReadInt((*args.input)[0]);
    ZGEOM* weapon = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!weapon)
        WriteInt((*args.output)[0], 0);
    else if (stristr(objectName(weapon), "Gun"))
        WriteInt((*args.output)[0], 1);
    else if (stristr(objectName(weapon), "Smg"))
        (*args.output)[0] = 2;
    else if (stristr(objectName(weapon), "Rifle"))
        (*args.output)[0] = 3;
    else
        (*args.output)[0] = 0;
}

void ZTrackLnkHM2If::PullWeapon(OpaqueCallParameters_t&)
{
    unsigned int weapon = trackLink->CreateWeapon();
    if (!weapon)
        trackLink->Parent();
    else
        trackLink->ActivateItem(weapon);
}

void ZTrackLnkHM2If::HolsterWeapon(OpaqueCallParameters_t&)
{
    unsigned int weapon = trackLink->GetWeapon();
    if (!weapon)
        trackLink->Parent();
    else
    {
        trackLink->RemoveAimTarget(0.0f, 0);
        trackLink->ConcealItem(weapon);
    }
}

void ZTrackLnkHM2If::SetWeaponTemplate(OpaqueCallParameters_t& args)
{
    trackLink->SetWeaponTemplate((int)(*args.input)[0]);
    trackLink->ResetWeapon();
}

void ZTrackLnkHM2If::AimWeaponAtGeom(OpaqueCallParameters_t& args)
{
    float position[3] = { 0.0f, 0.0f, 0.0f };
    int difficulty = Difficulty::Get();
    float delay = (4.0f - difficulty) * (1.0f / 6.0f);
    int ref = (*args.input)[0];
    if (ref)
        trackLink->SetAimTarget(ref, position, delay + 0.3f, 0);
    else
        trackLink->RemoveAimTarget(0.0f, 0);
}

void ZTrackLnkHM2If::AimWeaponAtPos(OpaqueCallParameters_t& args)
{
    float position[3];
    position[0] = (*args.input)[0];
    position[1] = (*args.input)[1];
    position[2] = (*args.input)[2];
    int difficulty = Difficulty::Get();
    trackLink->GetLocalPoint(position);
    float delay = (4.0f - difficulty) * (1.0f / 6.0f);
    trackLink->SetAimTarget(0, position, delay + 0.3f, 0);
}

void ZTrackLnkHM2If::FireWeapon(OpaqueCallParameters_t&)
{
    if (!trackLink->GetRHandWeapon())
        trackLink->Parent();
    else
        trackLink->FireWeapon(trackLink->GetWeapon(), 0.0f);
}

void ZTrackLnkHM2If::StopWeaponFire(OpaqueCallParameters_t&)
{
    ZItemWeapon* weapon = trackLink->GetRHandWeapon();
    if (weapon)
        weapon->SetState(IS_NORMAL, 0);
}

void ZTrackLnkHM2If::IsAimInPosition(OpaqueCallParameters_t& args)
{
    bool aiming = trackLink->IsAimInPosition();
    (*args.output)[0] = (int)aiming;
}

void ZTrackLnkHM2If::CheckFireTarget(OpaqueCallParameters_t& args)
{
    float forward[3], firePos[3], itemPos[3], itemMat[9];
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(trackLink->GetWeapon()));
    float target[3];
    bool aiming = trackLink->GetAimTarget(target);
    if (weapon && aiming)
    {
        if (!weapon->GetWeaponTemplate()->CanFireProjectiles())
        {
            weapon->GetItemTemplate();
            (*args.output)[0] = 0;
            return;
        }
        float fireMat[9];
        weapon->GetFirePosition(fireMat, firePos);
        weapon->GetItemRootTM(itemMat, itemPos);
        vmmul(firePos, itemMat);
        mmmul(fireMat, itemMat);
        vadd(firePos, itemPos);
        float direction[3];
        vsub(direction, target, firePos);
        vneg(forward, fireMat + 6);
        if ((trackLink->m_pBaseGeom->Control() & BaseGeomControl::InDrawSet) &&
            !(vangle(forward, direction) < 0.7853981634f))
            (*args.output)[0] = 0;
        else
        {
            weapon->SetTarget(target);
            (*args.output)[0] = 1;
        }
    }
    else
        WriteInt((*args.output)[0], 0);
}

void ZTrackLnkHM2If::SetHM2WeaponPrecision(OpaqueCallParameters_t& args)
{
    ZItemWeapon* weapon = trackLink->GetRHandWeapon();
    if (weapon && weapon->IsDerivedFrom(ZHM2ItemWeapon::TypeID))
    {
        float precision = (*args.input)[0];
        int difficulty = Difficulty::Get();
        static_cast<ZHM2ItemWeapon*>(weapon)->SetPrecision(precision * ((4.0f - difficulty) * (1.0f / 3.0f)));
    }
}

void ZTrackLnkHM2If::CalcWeaponPrecision(OpaqueCallParameters_t&)
{
    ZItemWeapon* weapon = trackLink->GetRHandWeapon();
    if (weapon && weapon->IsDerivedFrom(ZHM2ItemWeapon::TypeID))
        static_cast<ZHM2ItemWeapon*>(weapon)->CalcRandomVector();
}

void ZTrackLnkHM2If::IsVisibleInCamera(OpaqueCallParameters_t& args)
{
    int flags = trackLink->m_pBaseGeom->Control();
    (*args.output)[0] = flags & 0x1000;
}

void ZTrackLnkHM2If::MayCarryWeapon(OpaqueCallParameters_t& args)
{
    ZHITMAN2* hitman = GetHitmanGround();
    (*args.output)[0] = (int)hitman->MayCarryWeapon();
}

void ZTrackLnkHM2If::IsWeaponAllowed(OpaqueCallParameters_t& args)
{
    ZHITMAN2* hitman = GetHitmanGround();
    (*args.output)[0] = (int)hitman->IsWeaponsAllowed();
}

void ZTrackLnkHM2If::IsHitmanOnLadder(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = GetHitmanGround();
    (*args.output)[0] = (int)player->IsOnLadder();
}

void ZTrackLnkHM2If::IsThereAnything(OpaqueCallParameters_t& args)
{
    V3 position = {0.0f, 0.0f, 0.0f};
    V3 offset = {0.0f, 60.0f, 0.0f};
    trackLink->GetRootPoint(position);
    COLI hit;
    hit.ColiRef = 0;
    vcpy(hit.lp, position);
    hit.ln[0] = (*args.input)[0];
    hit.ln[1] = (*args.input)[1];
    hit.ln[2] = (*args.input)[2];
    vadd(hit.lp, offset);
    trackLink->GetRootVect(hit.ln);
    hit.m_bBothSides = false;

    unsigned int bits = (trackLink->m_pBaseGeom->Control() & GeomCollision::Background) |
        GeomCollision::Shot | GeomCollision::Coli3;
    trackLink->m_pBaseGeom->SetControl(0, bits);
    bool blocked = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &hit, GT_StdObjs, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, -1, true, true);
    trackLink->m_pBaseGeom->SetControl(bits, 0);
    (*args.output)[0] = (int)blocked;
}

void ZTrackLnkHM2If::IsClearAtTarget(OpaqueCallParameters_t& args)
{
    unsigned int bits = (trackLink->m_pBaseGeom->Control() & GeomCollision::Background) |
        GeomCollision::Shot | GeomCollision::Coli3;
    trackLink->m_pBaseGeom->SetControl(0, bits);
    unsigned int ref = ReadInt((*args.input)[0]);
    V3 vTarget = {0.0f, 0.0f, 0.0f};
    V3 position = {0.0f, 0.0f, 0.0f};
    V3 side = {25.0f, 0.0f, 0.0f};
    g_pSysInterface->m_engine->GeomRefToPtr(ref)->GetRootPoint(vTarget);
    M33 matrix;
    mreset(matrix);
    trackLink->GetRootMatPos(matrix, position);
    vmmul(side, matrix);
    WriteInt((*args.output)[0], 0);

    V3 leftOffset = {0.0f, 120.0f, 0.0f};
    COLI first;
    first.ColiRef = 0;
    vcpy(first.lp, position);
    vsub(first.lp, side);
    vcpy(first.ln, vTarget);
    vsub(first.ln, first.lp);
    vadd(first.lp, leftOffset);
    vscalar(first.ln, 1.1f);
    first.m_bBothSides = false;
    if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
        &first, GT_StdObjs, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, -1, false, true) &&
        first.ColiRef == ref)
    {
        V3 rightOffset = {0.0f, 120.0f, 0.0f};
        COLI second;
        second.ColiRef = 0;
        vcpy(second.lp, position);
        vadd(second.lp, side);
        vcpy(second.ln, vTarget);
        vsub(second.ln, second.lp);
        vadd(second.lp, rightOffset);
        vscalar(second.ln, 1.1f);
        second.m_bBothSides = false;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
            &second, GT_StdObjs, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, -1, false, true) &&
            second.ColiRef == ref)
            (*args.output)[0] = 1;
    }
    trackLink->m_pBaseGeom->SetControl(bits, 0);
}

void ZTrackLnkHM2If::IsAimingAtTarget(OpaqueCallParameters_t& args)
{
    float forward[3];
    float direction[3];
    float itemPos[3];
    float itemMat[9];
    float firePos[3];
    unsigned int ref = ReadInt((*args.input)[0]);
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(g_pSysInterface->m_engine->GeomRefToPtr(trackLink->GetWeapon()));
    float aim[3];
    bool aiming = trackLink->GetAimTarget(aim);
    if (weapon && aiming)
    {
        float fireMat[9];
        weapon->GetFirePosition(fireMat, firePos);
        weapon->GetItemRootTM(itemMat, itemPos);
        vmmul(firePos, itemMat);
        mmmul(fireMat, itemMat);
        vadd(firePos, itemPos);
        vsub(direction, aim, firePos);
        vneg(forward, fireMat + 6);
        COLI hit;
        hit.ColiRef = 0;
        vcpy(hit.lp, firePos);
        vcpy(hit.ln, direction);
        vscalar(hit.ln, 1.1f);
        hit.m_bBothSides = false;
        unsigned int bits = (trackLink->m_pBaseGeom->Control() & GeomCollision::Background) |
            GeomCollision::Shot | GeomCollision::Coli3;
        trackLink->m_pBaseGeom->SetControl(0, bits);
        bool blocked = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
            &hit, GT_StdObjs, GeomCollision::Background | GeomCollision::Shot | GeomCollision::Coli3, -1, false, true);
        trackLink->m_pBaseGeom->SetControl(bits, 0);
        g_pSysInterface->m_engine->GeomRefToBasePtr(hit.ColiRef);
        (*args.output)[0] = (blocked && hit.ColiRef == ref) ? 1 : 0;
    }
    else
        WriteInt((*args.output)[0], 0);
}

void ZTrackLnkHM2If::FreezeAim(OpaqueCallParameters_t&)
{
    trackLink->FreezeAimTarget();
}

void ZTrackLnkHM2If::GetHitmanFuzzyState(OpaqueCallParameters_t& args)
{
    ZHITMAN2* player = GetHitmanGround();
    WriteFloat((*args.output)[0], player->m_fuzzy->values[0]);
    (*args.output)[1] = player->m_fuzzy->values[1];
    WriteFloat((*args.output)[2], player->m_fuzzy->values[2]);
    WriteFloat((*args.output)[3], player->m_fuzzy->values[3]);
    WriteFloat((*args.output)[4], player->m_fuzzy->values[4]);
    (*args.output)[5] = player->m_fuzzy->values[5];
}

void ZTrackLnkHM2If::EvaluateFuzzy(OpaqueCallParameters_t& args)
{
    ActorFuzzyStateInput input;
    input.state = (*args.input)[0];
    input.values[0] = (*args.input)[1];
    input.values[1] = (*args.input)[2];
    input.values[2] = (*args.input)[3];
    input.values[3] = (*args.input)[4];
    input.values[4] = (*args.input)[5];
    input.values[5] = (*args.input)[6];
    input.values[6] = (*args.input)[7];
    input.values[7] = (*args.input)[8];

    ActorFuzzyStateOutput* output = trackLink->m_fuzzy.EvaluateFuzzy(trackLink, &input);
    (*args.output)[0] = output->state;
    (*args.output)[1] = output->values[0];
    (*args.output)[2] = output->values[1];
    (*args.output)[3] = output->values[2];
    (*args.output)[4] = output->values[3];
    (*args.output)[5] = output->values[4];
    (*args.output)[6] = output->values[5];
}

#include "hitman2/characters/actorfuzzyevaluate.inl"

void ZTrackLnkHM2If::SetFuzzyMode(OpaqueCallParameters_t& args)
{
    trackLink->m_fuzzy.SetFuzzyMode((*args.input)[0]);
}

// SLUS 0x1fe5d0. The earlier Windows virtual override throws "NIY".
// Retail registers the actor callback directly, leaving this body unused.
inline void ZTrackLnkHM2If::Resurrect(OpaqueCallParameters_t&)
{
    ModuleDebugBreak();
}

void ZTrackLnkHM2If::PushGoal(OpaqueCallParameters_t& args)
{
    PState* state = new PState;
    state->priority = (int)(*args.input)[0];
    state->goal = (int)(*args.input)[1];
    state->ref = (int)(*args.input)[2];
    bool changed = trackLink->m_goals.Push(state);
    WriteInt((*args.output)[0], (int)changed);
}

void ZTrackLnkHM2If::TopGoal(OpaqueCallParameters_t& args)
{
    PState* state = trackLink->m_goals.top();
    (*args.output)[0] = state->priority;
    (*args.output)[1] = state->goal;
    (*args.output)[2] = (int)state->ref;
}

void ZTrackLnkHM2If::PopGoal(OpaqueCallParameters_t& args)
{
    PStateQueue& queue = trackLink->m_goals;
    if (!queue.empty())
    {
        delete queue.top();
        queue.pop();
    }
}

inline void PStateQueue::Print()
{
    PState** const& last = c.end();
    if (c.begin() == last)
        return;

    PState** it = c.begin();
    do
    {
        const PState* state = *it;
        if (state->ref)
            g_pSysInterface->m_engine->GeomRefToPtr(state->ref);
        ++it;
    } while (it != c.end());
}

void ZTrackLnkHM2If::PrintQueue(OpaqueCallParameters_t& args)
{
    trackLink->Parent()->IsDerivedFrom(ZGROUP::TypeID);
    trackLink->m_goals.Print();
}

void ZTrackLnkHM2If::EraseGoal(OpaqueCallParameters_t& args)
{
    trackLink->Parent();
    PStateQueue& queue = trackLink->m_goals;
    if (!queue.empty())
        queue.EraseGoal((*args.input)[0]);
}

void ZTrackLnkHM2If::NoMoreGoals(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->m_goals.empty();
}

void ZTrackLnkHM2If::CastIntToSceneRef(OpaqueCallParameters_t& args)
{
    int value = (*args.input)[0];
    (*args.output)[0] = value;
}

static __forceinline void SlipHandItem(ZTRACKLNKHM2* const& trackLink,
    OpaqueCallParameters_t& args, bool left, int activateLine, int velocityLine)
{
    float matrix[9], samples[2][9];
    struct
    {
        float first[3], second[3], saved[3];
    } positions;

    ZItem* item = left ? trackLink->GetLHandItem() : trackLink->GetRHandItem();
    if (item)
    {
        item->SetState(IS_NORMAL, 0);
        if (left)
            trackLink->AttachLHandItem(0);
        else
            trackLink->AttachRHandItem(0);

        item->GetRootTM(matrix, positions.saved);
        ZBaseGeom* actor = trackLink->m_pBaseGeom;
        item->SetItemOwner(0, actor->GetOwner(true), true);
        item->SetRootTM(matrix, positions.saved);
        item->m_pBaseGeom->CalcMaxMin();

        unsigned int material = item->GetItemTemplate()->GetMaterial();
        ZEventBase* body = item->AddEventRunTime("ZGEOM_QRigidBody", 1);
        REH2_ACTIVATE_ITEM_BODY(body, material, activateLine);

        item->GetRootTM(samples[0], positions.first);
        item->GetRootTM(samples[1], positions.second);
        SRigidBodyVelocity velocity;
        mcpy(velocity.matrix, samples[0]);
        vcpy(velocity.position, positions.first);
        mcpy(velocity.nextMatrix, samples[1]);
        vcpy(velocity.nextPosition, positions.second);
        velocity.interval = 0.018f;
        float up[3] = {0.0f, 1.0f, 0.0f};
        vaddscalar(velocity.nextPosition, up, 1.8f);
        body->Call(EventType::Command, &velocity, REH2_REGISTER_MESSAGE("SetVelocity", velocityLine));

        (*args.output)[0] = (int)g_pSysInterface->m_engine->GeomPtrToRef(item);
    }
    else
        (*args.output)[0] = 0;
}

void ZTrackLnkHM2If::SlipRightHandItem(OpaqueCallParameters_t& args)
{
    SlipHandItem(trackLink, args, false, 963, 989);
}

void ZTrackLnkHM2If::SlipLeftHandItem(OpaqueCallParameters_t& args)
{
    SlipHandItem(trackLink, args, true, 1021, 1047);
}

// Both callbacks send the same message from within the recipient loop.
// Keep the stack accesses at the call site for the VC6 type checks.
#define BROADCAST_HELP(radius, line) \
    if (list->m_refs) \
    { \
        REH2_FOR_EACH_REF(list->m_refs, run, ref) \
        { \
            ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref); \
            if (target && target->IsDerivedFrom(ZActor::TypeID) && target->m_pBaseGeom->Active() && \
                target != trackLink) \
            { \
                float from[3] = {0.0f, 0.0f, 0.0f}, to[3] = {0.0f, 0.0f, 0.0f}; \
                HelpRequest::GetEndpoints(from, to, trackLink, target); \
                COLI collision; \
                vcpy(collision.lp, from); \
                vsub(collision.ln, to, from); \
                if (fast_fabs(collision.ln[1]) > 200.0f || vlen2(collision.ln) > (radius) * (radius)) \
                    continue; \
 \
                HelpRequest help; \
                help.position[0] = (*args.input)[0]; \
                help.position[1] = (*args.input)[1]; \
                help.position[2] = (*args.input)[2]; \
                help.type = (*args.input)[3]; \
                help.target = (int)(*args.input)[5]; \
                help.name = (*args.input)[4].object->getConstStringValue(); \
                help.source = g_pSysInterface->m_engine->GeomPtrToRef(trackLink); \
                unsigned short command = REH2_REGISTER_MESSAGE("HelpRequest", line); \
                trackLink->SendCommand(target, command, &help); \
            } \
        } \
    }

void ZTrackLnkHM2If::BroadcastHelpRequest(OpaqueCallParameters_t& args)
{
    g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 1073);
    RefRun run;
    ZLIST* list = FindNamedList("TrackLinkObjects");
    if (list)
    {
        if (ReadInt((*args.input)[5]))
        {
            (char*)trackLink->CalcTotalName(true);
            int targetRef = ReadInt((*args.input)[5]);
            (char*)g_pSysInterface->m_engine->GeomRefToPtr(targetRef)->CalcTotalName(true);
        }
        BROADCAST_HELP(500.0f, 1135);
    }
    g_pSysInterface->TimeStampCounter(REH2_SOURCE_FILE, 1144);
}

void ZTrackLnkHM2If::BroadcastHelpRequestRanged(OpaqueCallParameters_t& args)
{
    RefRun run;
    ZLIST* list = FindNamedList("TrackLinkObjects");
    if (list)
    {
        if (ReadInt((*args.input)[5]))
        {
            (char*)trackLink->CalcTotalName(true);
            int targetRef = ReadInt((*args.input)[5]);
            (char*)g_pSysInterface->m_engine->GeomRefToPtr(targetRef)->CalcTotalName(true);
        }
        float range = ReadFloat((*args.input)[6]);
        BROADCAST_HELP(range, 1231);
    }
}

#undef BROADCAST_HELP

void ZTrackLnkHM2If::SendHelpRequest(OpaqueCallParameters_t& args)
{
    int ref = ReadInt((*args.input)[0]);
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (target)
    {
        HelpRequest help;
        help.position[0] = ReadFloat((*args.input)[1]);
        help.position[1] = (*args.input)[2];
        help.position[2] = (*args.input)[3];
        help.type = (*args.input)[4];
        help.target = (int)(*args.input)[6];
        help.name = (*args.input)[5].object->getConstStringValue();
        help.source = g_pSysInterface->m_engine->GeomPtrToRef(trackLink);
        trackLink->SendCommand(target, REH2_REGISTER_MESSAGE("HelpRequest", 1271), &help);
    }
}

void ZTrackLnkHM2If::SetVisRange(OpaqueCallParameters_t&)
{
}

void ZTrackLnkHM2If::SetWeaponPrecision(OpaqueCallParameters_t& args)
{
    trackLink->SetWeaponPrecision((float)(*args.input)[0]);
}

void ZTrackLnkHM2If::IsObjectVisible(OpaqueCallParameters_t& args)
{
    VisibilityQuery query;
    query.seer = g_pSysInterface->m_engine->GeomPtrToRef(trackLink);
    query.object = (int)(*args.input)[0];
    query.visible = false;
    ZLIST* list = FindNamedList("TrackLinkObjects");
    if (list)
        list->SendCommand(REH2_REGISTER_MESSAGE("Msg_CheckVisibleTo", 1324), &query, 0);
    (*args.output)[0] = (int)query.visible;
}

void ZTrackLnkHM2If::EnablePickupClothes(OpaqueCallParameters_t& args)
{
    trackLink->m_pickupClothes = true;
}

void ZTrackLnkHM2If::DisablePickupClothes(OpaqueCallParameters_t& args)
{
    trackLink->DisablePickupClothes();
}

void ZTrackLnkHM2If::GetOriginalSuit(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr((int)(*args.input)[0]);
    OpaqueType_t* result = NewStringResult(args);
    if (geom && geom->IsDerivedFrom(ZActor::TypeID))
        result->setStringValue(static_cast<ZTRACKLNKHM2*>(geom)->GetOriginalDress());
    ReturnStringResult(args, result);
}

void ZTrackLnkHM2If::CreateItem(OpaqueCallParameters_t& args)
{
    ZGROUP* items = ItemsGroup();
    if (!items)
    {
        g_pSysInterface->m_engine->GetSceneCom()->PrintStatus();
        (*args.output)[0] = 0;
        return;
    }
    ZItemTemplate* info = static_cast<ZItemTemplate*>(items->FindGeom(
        (*args.input)[0].object->getConstStringValue(), 0));
    // Both failed lookups retain an otherwise unused stack bounds check.
    if (!info)
    {
        (void)(*args.input)[0];
        (*args.output)[0] = 0;
        return;
    }
    ZItem* item = info->CreateItem(g_pSysInterface->m_engine->m_pRoot);
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(item);
    if (!ref)
        (void)(*args.input)[0];
    (*args.output)[0] = (int)ref;
}

// SLUS retains this callback beside CreateItem. The SLUS and retail
// tables omit it. The output is initialized before either lookup.
inline void ZTrackLnkHM2If::CreateWeapon(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
    ZGROUP* weapons = WeaponsGroup();
    if (!weapons)
        return;
    ZItemTemplate* info = static_cast<ZItemTemplate*>(weapons->FindGeom(
        (*args.input)[0].object->getConstStringValue(), 0));
    if (info)
        (*args.output)[0] = (int)g_pSysInterface->m_engine->GeomPtrToRef(
            info->CreateItem(g_pSysInterface->m_engine->m_pRoot));
}

void ZTrackLnkHM2If::ActivateRagdoll(OpaqueCallParameters_t&)
{
    trackLink->SetActorState(ZActor::Inactive);
    trackLink->ActivateRagdollOrAnim();
    trackLink->SendCommand(REH2_REGISTER_MESSAGE("InventoryOwnerDied", 1411), 0, 0);
}

void ZTrackLnkHM2If::DeactivateRagdoll(OpaqueCallParameters_t&)
{
    trackLink->ActivateRagdoll(false, false, false);
    trackLink->SetActorState(ZActor::Active);
    trackLink->SendCommand(REH2_REGISTER_MESSAGE("InventoryOwnerResurrected", 1419), 0, 0);
    unsigned int refs[2];
    refs[0] = g_pSysInterface->m_engine->GeomPtrToRef(trackLink);
    refs[1] = ReadSceneCom("HitmanGround");
    if (refs[1])
        trackLink->SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(trackLink->GetActorList()),
            REH2_REGISTER_MESSAGE("Msg_SeerObjectAdd", 1426), refs);
}

void ZTrackLnkHM2If::EnableDrag(OpaqueCallParameters_t& args)
{
    trackLink->EnableDrag(false);
}

void ZTrackLnkHM2If::DisableDrag(OpaqueCallParameters_t& args)
{
    trackLink->EndDrag();
    trackLink->DisableDrag(false);
}

void ZTrackLnkHM2If::IsDragEnabled(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->IsDragEnabled();
}

void ZTrackLnkHM2If::ShootIntoGroundForced(OpaqueCallParameters_t&)
{
    float position[3];
    float matrix[9];
    trackLink->GetRootTM(matrix, position);
    trackLink->ShootIntoGround(position, true);
    trackLink->SetRootTM(matrix, position);
}

void ZTrackLnkHM2If::PFCheckPosition(OpaqueCallParameters_t& args)
{
    float point[3];
    point[0] = (float)(*args.input)[0];
    point[1] = (float)(*args.input)[1];
    point[2] = (float)(*args.input)[2];
    ZPathfinder3* finder = static_cast<ZPathfinder3*>(trackLink->GetPathFinder3());
    (*args.output)[0] = (int)finder->CheckPosition(point);
}

void ZTrackLnkHM2If::PFCheckLine(OpaqueCallParameters_t& args)
{
    float start[3];
    float end[3];
    start[0] = ReadFloat((*args.input)[0]);
    start[1] = ReadFloat((*args.input)[1]);
    start[2] = (float)(*args.input)[2];
    end[0] = (float)(*args.input)[3];
    end[1] = (float)(*args.input)[4];
    end[2] = (float)(*args.input)[5];
    ZPathfinder3* finder = static_cast<ZPathfinder3*>(trackLink->GetPathFinder3());
    WriteInt((*args.output)[0], finder->CheckLine(start, end, false));
}

void ZTrackLnkHM2If::MovePointTowardsActor(OpaqueCallParameters_t& args)
{
    float actor[3] = { 0.0f, 0.0f, 0.0f };
    float point[3];
    vset(point, ReadFloat((*args.input)[0]), ReadFloat((*args.input)[1]), ReadFloat((*args.input)[2]));
    float delta[3] = { 0.0f, 0.0f, 0.0f };
    trackLink->GetRootPoint(actor);
    vsub(delta, actor, point);
    vsetlen(delta, ReadFloat((*args.input)[3]));
    vadd(point, delta);
    point[1] += 200.0;
    (*args.output)[0] = point[0];
    WriteFloat((*args.output)[1], point[1]);
    WriteFloat((*args.output)[2], point[2]);
}

void ZTrackLnkHM2If::IsOnBack(OpaqueCallParameters_t& args)
{
    float matrix[9];
    trackLink->GetIKBoneMat(trackLink->PelvisBoneIndex(), matrix);
    int back = matrix[7] > 0.0f ? 1 : 0;
    (*args.output)[0] = back;
}

void ZTrackLnkHM2If::PlaySound(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
}

void ZTrackLnkHM2If::Bite(OpaqueCallParameters_t& args)
{
    float second = (*args.input)[2];
    float first = (*args.input)[1];
    trackLink->Bite((*args.input)[0].object->getConstStringValue(), first, second);
}

void ZTrackLnkHM2If::Punch(OpaqueCallParameters_t&)
{
    trackLink->Punch();
}

void ZTrackLnkHM2If::GetClosestCover(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->GetClosestCoverPoint(
        (int)(*args.input)[0], -1.0f, (int)(*args.input)[1] != 0);
}

void ZTrackLnkHM2If::GetClosestCoverDist(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->GetClosestCoverPoint(
        (*args.input)[0].value, (*args.input)[1].number, (*args.input)[2].value != 0);
}

void ZTrackLnkHM2If::GetClosestCoverPos(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->GetClosestCoverPoint(
        (float)(*args.input)[0], (float)(*args.input)[1],
        (float)(*args.input)[2], (float)(*args.input)[3], false);
}

void ZTrackLnkHM2If::GetClosestCoverDistPos(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->GetClosestCoverPoint(
        (float)(*args.input)[0], (float)(*args.input)[1],
        (float)(*args.input)[2], (float)(*args.input)[3], (*args.input)[4].value != 0);
}

void ZTrackLnkHM2If::GetCoverPointType(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->GetCoverPointType((int)(*args.input)[0]);
}

void ZTrackLnkHM2If::ReleaseCoverPoint(OpaqueCallParameters_t& args)
{
    trackLink->ReleaseCoverPoint((int)(*args.input)[0]);
}

void ZTrackLnkHM2If::CoverPointsExist(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->CoverPointsExist();
}

void ZTrackLnkHM2If::IsCoverValid(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->IsCoverValid((int)(*args.input)[0], (int)(*args.input)[1]);
}

void ZTrackLnkHM2If::SetHeightPenalty(OpaqueCallParameters_t& args)
{
    trackLink->SetHeightPenalty(
        (int)(*args.input)[0], (float)(*args.input)[1], (float)(*args.input)[2]);
}

void ZTrackLnkHM2If::GetClosestAlarmPoint(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->GetClosestAlarmPoint((int)(*args.input)[0], -1.0f);
}

void ZTrackLnkHM2If::ReleaseAlarmPoint(OpaqueCallParameters_t& args)
{
    trackLink->ReleaseAlarmPoint((int)(*args.input)[0]);
}

void ZTrackLnkHM2If::GetAlarmPointType(OpaqueCallParameters_t& args)
{
    int type = trackLink->GetAlarmPointType((int)(*args.input)[0]);
    (*args.output)[0] = type;
}

void ZTrackLnkHM2If::Slash(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle >= 0)
    {
        float start = (*args.input)[1];
        float end = (*args.input)[2];
        (*args.output)[0] = trackLink->Slash(PackedAnim(handle), end, start, -1.0f);
    }
}

void ZTrackLnkHM2If::SlashFromTo(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle >= 0)
    {
        float end = (*args.input)[2];
        float start = (*args.input)[1];
        float speed = (*args.input)[3];
        (*args.output)[0] = trackLink->Slash(PackedAnim(handle), speed, start, end);
    }
}

void ZTrackLnkHM2If::SetBloodAmount(OpaqueCallParameters_t& args)
{
    trackLink->SetBloodAmount((*args.input)[0]);
}

void ZTrackLnkHM2If::SetUBAnim(OpaqueCallParameters_t& args)
{
    if ((*args.input)[1].value)
    {
        int handle = (*args.input)[0].value;
        if (handle >= 0)
            trackLink->SetScriptUBAnim(PackedAnim(handle), true);
    }
    else
        trackLink->SetScriptUBAnim(0, false);
}

void ZTrackLnkHM2If::LockUBAnim(OpaqueCallParameters_t& args)
{
    trackLink->m_lockUBAnim = (int)(*args.input)[0] != 0;
}

void ZTrackLnkHM2If::MakeActorVisible(OpaqueCallParameters_t& args)
{
    ZLIST* list = FindNamedList("TrackLinkObjects");
    list->SendCommand(list, REH2_REGISTER_MESSAGE("Msg_ObjectAdd", 1739),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(trackLink));
}

void ZTrackLnkHM2If::MakeActorInvisible(OpaqueCallParameters_t& args)
{
    ZLIST* list = FindNamedList("TrackLinkObjects");
    list->SendCommand(list, REH2_REGISTER_MESSAGE("Msg_ObjectDel", 1746),
        (void*)g_pSysInterface->m_engine->GeomPtrToRef(trackLink));
}

void ZTrackLnkHM2If::IsWearingClothes(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)trackLink->IsWearingClothes();
}

void ZTrackLnkHM2If::FreezeActor(OpaqueCallParameters_t& args)
{
    trackLink->FreezeActor(true);
}

void ZTrackLnkHM2If::UnfreezeActor(OpaqueCallParameters_t& args)
{
    trackLink->FreezeActor(false);
}

void ZTrackLnkHM2If::GetCirclePos(OpaqueCallParameters_t& args)
{
    float center[3], position[3];
    center[0] = ReadFloat((*args.input)[0]);
    center[1] = ReadFloat((*args.input)[1]);
    center[2] = ReadFloat((*args.input)[2]);
    float radius = ReadFloat((*args.input)[3]);
    float angle = (float)(*args.input)[4] * 0.01745329252f;
    position[0] = center[0] + radius * fast_cos(angle);
    position[2] = center[2] + radius * fast_sin(angle);
    WriteFloat((*args.output)[0], position[0]);
    (*args.output)[1] = center[1];
    WriteFloat((*args.output)[2], position[2]);
}

void ZTrackLnkHM2If::SetActorDead(OpaqueCallParameters_t&)
{
    if (trackLink->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
        trackLink->SetAutoAimTarget(false);
}

void ZTrackLnkHM2If::AllowDisable(OpaqueCallParameters_t& args)
{
    if (trackLink->IsDerivedFrom(ZTRACKLNKHM2::TypeID))
    {
        if ((int)(*args.input)[0])
            trackLink->AllowDisable(true);
        else
            trackLink->AllowDisable(false);
    }
}

void ZTrackLnkHM2If::CheckPointNinjaHelper(OpaqueCallParameters_t& args)
{
    static char values[4];
    int index = (*args.input)[0];
    (*args.output)[0] = 0;
    if (index < 4)
    {
        values[index] = (char)(int)(*args.input)[1];
        int first = values[0];
        for (int i = 1; i < 4; ++i)
            if (values[i] != -1 && first != values[i])
                return;
        (*args.output)[0] = 1;
    }
}

static inline void DetachWeaponLight(ZItem* item)
{
    if (item && item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        ZGEOM* light = g_pSysInterface->m_engine->GeomRefToPtr(
            static_cast<ZItemWeapon*>(item)->GetMuzzleLight());
        CListUser* list = g_pSysInterface->m_engine->GetListUser();
        if (light && light->IsDerivedFrom(ZLIGHT::TypeID))
            list->DisconnectFromAllMembers(light->m_pBaseGeom);
    }
}

void ZTrackLnkHM2If::DetachWeaponsFromLightList(OpaqueCallParameters_t&)
{
    DetachWeaponLight(trackLink->GetRHandItem());
    DetachWeaponLight(trackLink->GetLHandItem());
}

void ZTrackLnkHM2If::AutoAimRemoveAsTarget(OpaqueCallParameters_t&)
{
    ZHITMAN2* hitman = GetHitmanGround();
    hitman->SetAutoAimNotTarget(g_pSysInterface->m_engine->GeomPtrToRef(trackLink));
}

void ZTrackLnkHM2If::CreateBloodStain(OpaqueCallParameters_t&)
{
    ZBloodStains* stains = ReadSceneGeom<ZBloodStains>("rBloodStains");
    if (stains)
    {
        COLI hit;
        hit.lp[0] = hit.lp[1] = hit.lp[2] = 0.0f;
        trackLink->GetRootPoint(hit.lp);
        hit.lp[1] += 100.0f;
        hit.ln[0] = 0.0f;
        hit.ln[1] = -200.0f;
        hit.ln[2] = 0.0f;
        if (g_pSysInterface->m_engine->m_pRoot->ChkLineColi(
            &hit, GT_StdObjs, GeomCollision::Background, -1, true, false))
            stains->CreateBloodStain(&hit, 0, 80.0f);
    }
}
