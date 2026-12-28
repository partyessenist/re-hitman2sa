#ifndef REH2_GUARDARBITER_IF_H
#define REH2_GUARDARBITER_IF_H

#include "engine/ScriptInterfaces/zgeom_if.h"

class ZActionArbiter;

class CGuardArbiter_if : public ZGeomIf
{
public:
    typedef void (CGuardArbiter_if::*CallMethod)(OpaqueCallParameters_t&);
    explicit CGuardArbiter_if(ZActionArbiter*);
    CGuardArbiter_if(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~CGuardArbiter_if();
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
    virtual const char* getTypeName() { return "GuardArbiter_if"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void Reset(OpaqueCallParameters_t&);
    void BroadCastTarget(OpaqueCallParameters_t&);
    void BroadCastTargetMsg(OpaqueCallParameters_t&);
    void CharacterDied(OpaqueCallParameters_t&);
    void AttackingTarget(OpaqueCallParameters_t&);
    void StandDown(OpaqueCallParameters_t&);
    void ApproachCrimeScene(OpaqueCallParameters_t&);
    void BroadcastMessage(OpaqueCallParameters_t&);
    void BroadcastMessage_i(OpaqueCallParameters_t&);
    void BroadcastMessagePos(OpaqueCallParameters_t&);
    void BroadcastMessageRef(OpaqueCallParameters_t&);
    void BroadcastMessageClosestN(OpaqueCallParameters_t&);
    void BroadcastMessageClosestNRef(OpaqueCallParameters_t&);
    void BroadcastMessageClosestNRef_i(OpaqueCallParameters_t&);
    void SetSharedRef(OpaqueCallParameters_t&);
    void GetSharedRef(OpaqueCallParameters_t&);
    void QueryAttackTarget(OpaqueCallParameters_t&);
    void SetArbiterTarget(OpaqueCallParameters_t&);
    void UpdateArbiterAttackTime(OpaqueCallParameters_t&);

    ZActionArbiter* arbiter;
};

#endif
