#ifndef REH2_TRACKLNK_HM2_IF_H
#define REH2_TRACKLNK_HM2_IF_H

#include "engine/ScriptInterfaces/actor_if.h"

class ZTRACKLNKHM2;

class ZTrackLnkHM2If : public ZActorIf
{
public:
    typedef void (ZTrackLnkHM2If::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZTrackLnkHM2If(ZTRACKLNKHM2*);
    ZTrackLnkHM2If(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZTrackLnkHM2If();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "TrackLnk_HM2_if"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    virtual void PlaySound(OpaqueCallParameters_t&);
    void SetWeaponTemplate(OpaqueCallParameters_t&);
    void GetWeaponType(OpaqueCallParameters_t&);
    void PullWeapon(OpaqueCallParameters_t&);
    void HolsterWeapon(OpaqueCallParameters_t&);
    void AimWeaponAtPos(OpaqueCallParameters_t&);
    void AimWeaponAtGeom(OpaqueCallParameters_t&);
    void IsAimInPosition(OpaqueCallParameters_t&);
    void FreezeAim(OpaqueCallParameters_t&);
    void FireWeapon(OpaqueCallParameters_t&);
    void StopWeaponFire(OpaqueCallParameters_t&);
    void CheckFireTarget(OpaqueCallParameters_t&);
    void SetHM2WeaponPrecision(OpaqueCallParameters_t&);
    void CalcWeaponPrecision(OpaqueCallParameters_t&);
    void IsAimingAtTarget(OpaqueCallParameters_t&);
    void GetHitmanFuzzyState(OpaqueCallParameters_t&);
    void SetFuzzyMode(OpaqueCallParameters_t&);
    void EvaluateFuzzy(OpaqueCallParameters_t&);
    void Resurrect(OpaqueCallParameters_t&);
    void PushGoal(OpaqueCallParameters_t&);
    void TopGoal(OpaqueCallParameters_t&);
    void PopGoal(OpaqueCallParameters_t&);
    void PrintQueue(OpaqueCallParameters_t&);
    void EraseGoal(OpaqueCallParameters_t&);
    void CastIntToSceneRef(OpaqueCallParameters_t&);
    void NoMoreGoals(OpaqueCallParameters_t&);
    void SlipRightHandItem(OpaqueCallParameters_t&);
    void SlipLeftHandItem(OpaqueCallParameters_t&);
    void BroadcastHelpRequest(OpaqueCallParameters_t&);
    void BroadcastHelpRequestRanged(OpaqueCallParameters_t&);
    void SendHelpRequest(OpaqueCallParameters_t&);
    void SetVisRange(OpaqueCallParameters_t&);
    void SetWeaponPrecision(OpaqueCallParameters_t&);
    void IsObjectVisible(OpaqueCallParameters_t&);
    void EnablePickupClothes(OpaqueCallParameters_t&);
    void DisablePickupClothes(OpaqueCallParameters_t&);
    void GetOriginalSuit(OpaqueCallParameters_t&);
    void IsWearingClothes(OpaqueCallParameters_t&);
    void CreateItem(OpaqueCallParameters_t&);
    void CreateWeapon(OpaqueCallParameters_t&);
    void ActivateRagdoll(OpaqueCallParameters_t&);
    void DeactivateRagdoll(OpaqueCallParameters_t&);
    void EnableDrag(OpaqueCallParameters_t&);
    void DisableDrag(OpaqueCallParameters_t&);
    void ShootIntoGroundForced(OpaqueCallParameters_t&);
    void PFCheckPosition(OpaqueCallParameters_t&);
    void PFCheckLine(OpaqueCallParameters_t&);
    void MovePointTowardsActor(OpaqueCallParameters_t&);
    void IsOnBack(OpaqueCallParameters_t&);
    void Bite(OpaqueCallParameters_t&);
    void Punch(OpaqueCallParameters_t&);
    void Slash(OpaqueCallParameters_t&);
    void SlashFromTo(OpaqueCallParameters_t&);
    void GetClosestCover(OpaqueCallParameters_t&);
    void GetClosestCoverDist(OpaqueCallParameters_t&);
    void GetClosestCoverPos(OpaqueCallParameters_t&);
    void GetClosestCoverDistPos(OpaqueCallParameters_t&);
    void GetCoverPointType(OpaqueCallParameters_t&);
    void ReleaseCoverPoint(OpaqueCallParameters_t&);
    void CoverPointsExist(OpaqueCallParameters_t&);
    void IsCoverValid(OpaqueCallParameters_t&);
    void SetHeightPenalty(OpaqueCallParameters_t&);
    void GetClosestAlarmPoint(OpaqueCallParameters_t&);
    void ReleaseAlarmPoint(OpaqueCallParameters_t&);
    void GetAlarmPointType(OpaqueCallParameters_t&);
    void Breathe(OpaqueCallParameters_t&);
    void SetBloodAmount(OpaqueCallParameters_t&);
    void LockUBAnim(OpaqueCallParameters_t&);
    void SetUBAnim(OpaqueCallParameters_t&);
    void MakeActorVisible(OpaqueCallParameters_t&);
    void MakeActorInvisible(OpaqueCallParameters_t&);
    void FreezeActor(OpaqueCallParameters_t&);
    void UnfreezeActor(OpaqueCallParameters_t&);
    void IsBodyReported(OpaqueCallParameters_t&);
    void SetBodyUnconscious(OpaqueCallParameters_t&);
    void IsBodyUnconscious(OpaqueCallParameters_t&);
    void IsClearAtTarget(OpaqueCallParameters_t&);
    void IsThereAnything(OpaqueCallParameters_t&);
    void IsVisibleInCamera(OpaqueCallParameters_t&);
    void MayCarryWeapon(OpaqueCallParameters_t&);
    void IsWeaponAllowed(OpaqueCallParameters_t&);
    void IsHitmanOnLadder(OpaqueCallParameters_t&);
    void GetCirclePos(OpaqueCallParameters_t&);
    void SetActorDead(OpaqueCallParameters_t&);
    void AllowDisable(OpaqueCallParameters_t&);
    void CheckPointNinjaHelper(OpaqueCallParameters_t&);
    void IsDragEnabled(OpaqueCallParameters_t&);
    void DetachWeaponsFromLightList(OpaqueCallParameters_t&);
    void AutoAimRemoveAsTarget(OpaqueCallParameters_t&);
    void CreateBloodStain(OpaqueCallParameters_t&);

    ZTRACKLNKHM2* trackLink;
};

#endif
