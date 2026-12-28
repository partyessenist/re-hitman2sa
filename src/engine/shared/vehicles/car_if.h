#ifndef REH2_CAR_IF_H
#define REH2_CAR_IF_H

#include "engine/shared/vehicles/vehicle_if.h"

class ZCar;

class ZCarIf : public ZVehicleIf
{
public:
    typedef void (ZCarIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZCarIf(ZCar*);
    ZCarIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZCarIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual const char* getTypeName() { return "Car_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void ramNuked();
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void InitCarPosDir(OpaqueCallParameters_t&);
    void DriveToSplineVal(OpaqueCallParameters_t&);
    void SoundEngineStart(OpaqueCallParameters_t&);
    void SoundEngineStop(OpaqueCallParameters_t&);
    void SoundSpeedUp(OpaqueCallParameters_t&);
    void SoundAirBreak(OpaqueCallParameters_t&);
    void SoundGearShift(OpaqueCallParameters_t&);
    void SetSoundParams(OpaqueCallParameters_t&);
    void SetSkidPitch(OpaqueCallParameters_t&);
    void SetSoundScramble(OpaqueCallParameters_t&);

    ZCar* car;
};

#endif
