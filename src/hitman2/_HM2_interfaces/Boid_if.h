#ifndef REH2_BOID_IF_H
#define REH2_BOID_IF_H

#include "engine/ScriptInterfaces/zgeom_if.h"

class ZBoid;
struct AnimHeader;

class ZBoidIf : public ZGeomIf
{
public:
    typedef void (ZBoidIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZBoidIf(ZBoid*);
    ZBoidIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZBoidIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual const char* getTypeName() { return "Boid_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void SetSpeed(OpaqueCallParameters_t&);
    void SetMinMaxForce(OpaqueCallParameters_t&);
    void SetMinMaxSpeed(OpaqueCallParameters_t&);
    void SetMass(OpaqueCallParameters_t&);
    void SetForceConstraint(OpaqueCallParameters_t&);
    void SetUpVector(OpaqueCallParameters_t&);
    void SetVisionRangeAndAngle(OpaqueCallParameters_t&);
    void SetPos(OpaqueCallParameters_t&);
    void ApplyConstantForce(OpaqueCallParameters_t&);
    void EnableBanking(OpaqueCallParameters_t&);
    void UpdateLocalSpace(OpaqueCallParameters_t&);
    void ShootIntoGround(OpaqueCallParameters_t&);
    void UsePriorities(OpaqueCallParameters_t&);
    void DisableBoid(OpaqueCallParameters_t&);
    void IgnoreBoid(OpaqueCallParameters_t&);
    void GetBoidSoundSet(OpaqueCallParameters_t&);
    void getAnimHandle(OpaqueCallParameters_t&);
    void PlayAnim(OpaqueCallParameters_t&);
    void PlayAnimLoop(OpaqueCallParameters_t&);
    void PlayAnimSegment(OpaqueCallParameters_t&);
    void DisableAllBehaviors(OpaqueCallParameters_t&);
    void EnableFleeBehavior(OpaqueCallParameters_t&);
    void EnableWander2DBehavior(OpaqueCallParameters_t&);
    void EnableSeparationBehavior(OpaqueCallParameters_t&);
    void EnableCohesionBehavior(OpaqueCallParameters_t&);
    void EnableAllignmentBehavior(OpaqueCallParameters_t&);
    void EnableFallBehavior(OpaqueCallParameters_t&);
    void EnableStayInBoxBehavior(OpaqueCallParameters_t&);
    void EnableFollowWaypointsBehavior(OpaqueCallParameters_t&);
    void SetBloodAmount(OpaqueCallParameters_t&);
    void PlayBoidSound(OpaqueCallParameters_t&);

    AnimHeader* getAnimHeader(const char* name);
    int PlayAnimSegment(AnimHeader*, unsigned int, float, float, float, float);

    ZBoid* boid;
};

#endif
