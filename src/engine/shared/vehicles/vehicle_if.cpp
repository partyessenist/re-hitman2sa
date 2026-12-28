#include "engine/ScriptInterfaces/geometry_factory.h"
#include "vehicle_if.h"
#include "vehicle.h"

DEFINE_CALL_TABLE(ZVehicleIf, 50)

inline void ZVehicleIf::ramNuked() {}

ZVehicleIf::ZVehicleIf(ZVehicle* object)
    : ZMoveOnSplineIf(object), vehicle(object)
{
    incMapCount();
}

ZVehicleIf::~ZVehicleIf() {}

DEFINE_GEOMETRY_SERIALIZATION(ZVehicleIf, ZMoveOnSplineIf, ZVehicle, vehicle)

void ZVehicleIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZMoveOnSplineIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

// Unlike ZCarIf and ZMoveOnSplineIf, SLUS puts incMapCount between
// produce and consume here (0x38e140, 0x38e190, 0x38e1c0).
DEFINE_GEOMETRY_PRODUCERS(ZVehicleIf, ZVehicle)
DEFINE_INSTANCE_COUNT(ZVehicleIf)
DEFINE_GEOMETRY_CONSUMER(ZVehicleIf)
DEFINE_GEOMETRY_CLEAN(ZVehicleIf)

DEFINE_INSTANCE_METHODS(ZVehicleIf)

void ZVehicleIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(DriveFwdToSplineVal, "DriveFwdToSplineVal", "", "Float fSplVal, Int bStopAtDst");
    REGISTER_SCRIPT_CALL(DriveBkwToSplineVal, "DriveBkwToSplineVal", "", "Float fSplVal, Int bStopAtDst");
    REGISTER_SCRIPT_CALL(SetTurnDirMode, "SetTurnDirMode", "", "Int iTurnDirMode");
    REGISTER_SCRIPT_CALL(UseWarnSystem, "UseWarnSystem", "", "Int enabled");

    methods.registerCalls = false;
    ZMoveOnSplineIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(ZVehicleIf, ZMoveOnSplineIf)

void ZVehicleIf::DriveFwdToSplineVal(OpaqueCallParameters_t& args)
{
    vehicle->DriveFwdToSplineVal((*args.input)[0].number, (*args.input)[1].value != 0);
}

void ZVehicleIf::DriveBkwToSplineVal(OpaqueCallParameters_t& args)
{
    vehicle->DriveBkwToSplineVal((*args.input)[0].number, (*args.input)[1].value != 0);
}

void ZVehicleIf::SetTurnDirMode(OpaqueCallParameters_t& args)
{
    vehicle->turnDirMode = (*args.input)[0].value;
}

void ZVehicleIf::UseWarnSystem(OpaqueCallParameters_t& args)
{
    vehicle->UseWarnSystem((*args.input)[0].value != 0);
}
