#ifndef REH2_VEHICLE_IF_H
#define REH2_VEHICLE_IF_H

#include "engine/shared/vehicles/moveonspline_if.h"

class ZVehicle;

class ZVehicleIf : public ZMoveOnSplineIf
{
public:
    typedef void (ZVehicleIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZVehicleIf(ZVehicle*);
    ZVehicleIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZVehicleIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual const char* getTypeName() { return "Vehicle_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void ramNuked();
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void DriveFwdToSplineVal(OpaqueCallParameters_t&);
    void DriveBkwToSplineVal(OpaqueCallParameters_t&);
    void SetTurnDirMode(OpaqueCallParameters_t&);
    void UseWarnSystem(OpaqueCallParameters_t&);

    ZVehicle* vehicle;
};

#endif
