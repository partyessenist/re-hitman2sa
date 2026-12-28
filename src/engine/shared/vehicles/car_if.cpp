#include "engine/ScriptInterfaces/geometry_factory.h"
#include "car_if.h"
#include "car.h"

DEFINE_CALL_TABLE(ZCarIf, 50)

inline void ZCarIf::ramNuked() {}

ZCarIf::ZCarIf(ZCar* object)
    : ZVehicleIf(object), car(object)
{
    incMapCount();
}

ZCarIf::~ZCarIf() {}

DEFINE_GEOMETRY_SERIALIZATION(ZCarIf, ZVehicleIf, ZCar, car)

void ZCarIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZVehicleIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

DEFINE_COUNTED_GEOMETRY_FACTORY(ZCarIf, ZCar)

DEFINE_INSTANCE_METHODS(ZCarIf)

void ZCarIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(InitCarPosDir, "InitCarPosDir", "", "Int bForward");
    REGISTER_SCRIPT_CALL(DriveToSplineVal, "DriveToSplineVal", "", "Float fSplVal, Int bStopAtDst");
    REGISTER_SCRIPT_CALL(SoundEngineStart, "SoundEngineStart", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(SoundEngineStop, "SoundEngineStop", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(SoundSpeedUp, "SoundSpeedUp", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(SoundAirBreak, "SoundAirBreak", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(SoundGearShift, "SoundGearShift", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(SetSoundParams, "SetSoundParams", "", "");
    REGISTER_SCRIPT_CALL(SetSkidPitch, "SetSkidPitch", "", "Int lPitch");
    REGISTER_SCRIPT_CALL(SetSoundScramble, "SetSoundScramble", "", "Float volume, Float scale, Int count");

    methods.registerCalls = false;
    ZVehicleIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(ZCarIf, ZVehicleIf)

void ZCarIf::InitCarPosDir(OpaqueCallParameters_t& args)
{
    car->InitCarPosDir((*args.input)[0].value != 0);
}

void ZCarIf::DriveToSplineVal(OpaqueCallParameters_t& args)
{
    car->DriveToSplineVal((*args.input)[0].number, (*args.input)[1].value != 0);
}

void ZCarIf::SoundEngineStart(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = car->SoundEngineStart();
}

void ZCarIf::SoundEngineStop(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = car->SoundEngineStop();
}

void ZCarIf::SoundSpeedUp(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = car->SoundSpeedUp();
}

void ZCarIf::SoundAirBreak(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = car->SoundAirBreak();
}

void ZCarIf::SoundGearShift(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = car->SoundGearShift();
}

void ZCarIf::SetSoundParams(OpaqueCallParameters_t&)
{
    car->SetSoundParams();
}

void ZCarIf::SetSkidPitch(OpaqueCallParameters_t& args)
{
    car->SetSkidPitch((*args.input)[0].value);
}

void ZCarIf::SetSoundScramble(OpaqueCallParameters_t& args)
{
    car->SetSoundScramble((*args.input)[0].number, (*args.input)[1].number,
                          (*args.input)[2].value);
}
