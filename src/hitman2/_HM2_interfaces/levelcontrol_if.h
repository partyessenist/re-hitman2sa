#ifndef REH2_LEVELCONTROL_IF_H
#define REH2_LEVELCONTROL_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class CLevelControl;

class CLevelControl_if : public OpaqueType_t
{
public:
    typedef void (CLevelControl_if::*CallMethod)(OpaqueCallParameters_t&);
    CLevelControl_if();
    CLevelControl_if(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~CLevelControl_if();
    static OpaqueType_t* __fastcall produce(int);
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    static void clean();
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "LevelControl_if"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    CLevelControl* GetLevelControl();
    void CharacterKilled(OpaqueCallParameters_t&);
    void CharacterHarmed(OpaqueCallParameters_t&);
    void IncHeadshots(OpaqueCallParameters_t&);
    void IncAlerts(OpaqueCallParameters_t&);
    void IncCloseEncounters(OpaqueCallParameters_t&);
    void MissionFailed(OpaqueCallParameters_t&);
    void MissionCompleted(OpaqueCallParameters_t&);
    void GetSuitName(OpaqueCallParameters_t&);
    void IsDeadBody(OpaqueCallParameters_t&);
    void IsCharacterArmed(OpaqueCallParameters_t&);
    void IsChangingClothes(OpaqueCallParameters_t&);
    void IsDraggingBody(OpaqueCallParameters_t&);
    void IsRunning(OpaqueCallParameters_t&);
    void IsWalking(OpaqueCallParameters_t&);
    void IsSneaking(OpaqueCallParameters_t&);
    void IsCharacter(OpaqueCallParameters_t&);
    void IsKilling(OpaqueCallParameters_t&);
    void IsPunching(OpaqueCallParameters_t&);
    void IsIllegal(OpaqueCallParameters_t&);
    void IsClimbingThroughWindow(OpaqueCallParameters_t&);
    void IsPickingLock(OpaqueCallParameters_t&);
    void IsScopeMode(OpaqueCallParameters_t&);
    void IsMapMode(OpaqueCallParameters_t&);
    void WeaponCharacterOperations(OpaqueCallParameters_t&);
    void GetDoorState(OpaqueCallParameters_t&);
    void SetActorAnger(OpaqueCallParameters_t&);
    void SendCommand(OpaqueCallParameters_t&);
    void SendCommand_r(OpaqueCallParameters_t&);
    void FindActor(OpaqueCallParameters_t&);
    void TerminateScene(OpaqueCallParameters_t&);
    void SetAmbientLightMultiplier(OpaqueCallParameters_t&);
    void SetAmbientLightMultiplierList(OpaqueCallParameters_t&);
    void RemoveItemFromInventory(OpaqueCallParameters_t&);
    void AddItemToHitman(OpaqueCallParameters_t&);
    void HasWeaponInInventory(OpaqueCallParameters_t&);
    void SetAimActorRequestMode(OpaqueCallParameters_t&);
    void DrawSpline(OpaqueCallParameters_t&);
    void GetCameraAngles(OpaqueCallParameters_t&);
    void IsHitmanDead(OpaqueCallParameters_t&);
    void AddSaveGame(OpaqueCallParameters_t&);
    void MapActionStrings(OpaqueCallParameters_t&);
    void GCStartEffect(OpaqueCallParameters_t&);
    void OnHitmanDamageNotifyRef(OpaqueCallParameters_t&);
    void ForceHitmanLookaround(OpaqueCallParameters_t&);
};

#endif
