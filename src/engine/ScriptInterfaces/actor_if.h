#ifndef REH2_ACTOR_IF_H
#define REH2_ACTOR_IF_H

#include "engine/ScriptInterfaces/tracklink_if.h"

class ZActor;

class ZActorIf : public ZLinkIf
{
public:
    typedef void (ZActorIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZActorIf(ZActor*);
    ZActorIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZActorIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual const char* getTypeName() { return "Actor_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void UsePathFinder(OpaqueCallParameters_t&);
    void SetPathThightness(OpaqueCallParameters_t&);
    void Die(OpaqueCallParameters_t&);
    void DieByForce(OpaqueCallParameters_t&);
    void Resurrect(OpaqueCallParameters_t&);
    void CreateMoveSet(OpaqueCallParameters_t&);
    void ReplaceMove(OpaqueCallParameters_t&);
    void SetActiveMoveSet(OpaqueCallParameters_t&);
    void MoveToAbsPosition(OpaqueCallParameters_t&);
    void MoveToAbsPositionDir(OpaqueCallParameters_t&);
    void MoveToAbsPositionPitched(OpaqueCallParameters_t&);
    void MoveToAbsPositionDirPitched(OpaqueCallParameters_t&);
    void MoveToSceneLocation(OpaqueCallParameters_t&);
    void MoveToSceneLocationWithForceToGroundLevel(OpaqueCallParameters_t&);
    void BeamToRef(OpaqueCallParameters_t&);
    void SetMoveSpeedMultiplier(OpaqueCallParameters_t&);
    void SetStopDistance(OpaqueCallParameters_t&);
    void SetMoveSetChangeDistance(OpaqueCallParameters_t&);
    void GetDistanceToPathEnd(OpaqueCallParameters_t&);
    void Stop(OpaqueCallParameters_t&);
    void ShootIntoGround(OpaqueCallParameters_t&);
    void ShootIntoWater(OpaqueCallParameters_t&);
    void ShootIntoDynamic(OpaqueCallParameters_t&);
    void GetInitialRefPos(OpaqueCallParameters_t&);
    void EnableMovePool(OpaqueCallParameters_t&);
    void DisableMovePool(OpaqueCallParameters_t&);
    void LookAt(OpaqueCallParameters_t&);
    void GetActorSoundSet(OpaqueCallParameters_t&);
    void GetActorVoicePitch(OpaqueCallParameters_t&);
    void AddClothesSound(OpaqueCallParameters_t&);
    void SetWeightRadius(OpaqueCallParameters_t&);
    void SetVisRangeSpeed(OpaqueCallParameters_t&);
    void SetVisLightMultiplier(OpaqueCallParameters_t&);
    void PlaceInMovingGroup(OpaqueCallParameters_t&);
    void RemoveFromMovingGroup(OpaqueCallParameters_t&);
    void GiveRoomHint(OpaqueCallParameters_t&);
    void SetStatusString(OpaqueCallParameters_t&);

    // Inferred helpers shared by the Windows and PS2 callback sequences.
    void SendVisibilityCommand(OpaqueCallParameters_t& args, const char* message, int line);
    void SetPitchedSpeed(float speed);
    void FindPathTo(float* end, float* direction);
    void GetSceneTransform(ZGEOM* target, float* matrix, float* pos);
    void MoveToSceneTransform(float* matrix, float* pos);
    void CopyTransform(ZGEOM* target);

    void calcPositionInBox(ZGEOM*, float*, float*);
    ZActor* actor;
};

#endif
