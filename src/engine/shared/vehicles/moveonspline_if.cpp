#include "engine/ScriptInterfaces/geometry_factory.h"
#include "moveonspline_if.h"
#include "moveonspline.h"
#include "engine/shared/moveutils/movealongpath.h"

DEFINE_CALL_TABLE(ZMoveOnSplineIf, 50)

inline void ZMoveOnSplineIf::ramNuked() {}

ZMoveOnSplineIf::ZMoveOnSplineIf(ZMoveOnSpline* object)
    : ZGeomIf(object), movement(object)
{
    incMapCount();
}

ZMoveOnSplineIf::~ZMoveOnSplineIf() {}

DEFINE_GEOMETRY_SERIALIZATION(ZMoveOnSplineIf, ZGeomIf, ZMoveOnSpline, movement)

void ZMoveOnSplineIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZGeomIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

DEFINE_COUNTED_GEOMETRY_FACTORY(ZMoveOnSplineIf, ZMoveOnSpline)

DEFINE_INSTANCE_METHODS(ZMoveOnSplineIf)

void ZMoveOnSplineIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(SetMoveParams, "SetMoveParams",
        "", "Float fDefaultSpeed, Float fDefaultAccel, Float fStopDeccel, Float fTurnSpd");
    REGISTER_SCRIPT_CALL(InitSplineVal, "InitSplineVal", "", "Float fSplineVal");
    REGISTER_SCRIPT_CALL(FindSplineVal, "FindSplineVal", "Float a", "SceneRef ref, Float fStepSize");
    REGISTER_SCRIPT_CALL(MoveToRef, "MoveToRef", "", "SceneRef ref, Float fStepSize, Int bStopAtDst");
    REGISTER_SCRIPT_CALL(GetSplineVal, "GetSplineVal", "Float a", "");
    REGISTER_SCRIPT_CALL(GetRefToPath, "GetRefToPath", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(OffsetSplineVal, "OffsetSplineVal", "Float a", "Float fDeltaDist");
    REGISTER_SCRIPT_CALL(Stop, "Stop", "", "Float fStopDist");
    REGISTER_SCRIPT_CALL(MoveToSplineVal, "MoveToSplineVal", "", "Float fSplVal, Int bStopAtDst");
    REGISTER_SCRIPT_CALL(SetPath, "SetPath", "", "SceneRef ref, Float fSplVal");
    REGISTER_SCRIPT_CALL(SetNextPath, "SetNextPath", "", "SceneRef ref, Float fNextSplVal");
    REGISTER_SCRIPT_CALL(Hide, "Hide", "", "Int bDoHide");
    REGISTER_SCRIPT_CALL(PathLen, "PathLen", "Float a", "");
    REGISTER_SCRIPT_CALL(DieRemove, "DieRemove", "", "SceneRef ref, Int iNumFrames");
    REGISTER_SCRIPT_CALL(Resurrect, "Resurrect", "", "Float fSplineVal");
    REGISTER_SCRIPT_CALL(GetExitRef, "GetExitRef", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(GetDeploymentRef, "GetDeploymentRef", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(GetCurrentSoundSet, "GetCurrentSoundSet", "SoundSetRef result", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(SetMoveSoundParams, "SetMoveSoundParams", "", "Int lPitchInit, Float fPitchStep");
    REGISTER_SCRIPT_CALL(SetRollingSoundParams, "SetRollingSoundParams", "", "Int lPitchInit, Float fPitchStep");
    REGISTER_SCRIPT_CALL(StartMoveSound, "StartMoveSound", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(StartRollingSound, "StartRollingSound", "SoundRef result", "");
    REGISTER_SCRIPT_CALL(StopMoveSound, "StopMoveSound", "", "");
    REGISTER_SCRIPT_CALL(StopRollingSound, "StopRollingSound", "", "");
    REGISTER_SCRIPT_CALL(PlayAnimSegment, "PlayAnimSegment",
        "", "String animName, Float fStartFrame, Float fEndFrame, Float fSpeed");

    methods.registerCalls = false;
    ZGeomIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(ZMoveOnSplineIf, ZGeomIf)

void ZMoveOnSplineIf::SetMoveParams(OpaqueCallParameters_t& args)
{
    movement->SetMoveParams((*args.input)[0].number, (*args.input)[1].number,
                            (*args.input)[2].number, (*args.input)[3].number);
}

void ZMoveOnSplineIf::InitSplineVal(OpaqueCallParameters_t& args)
{
    movement->InitSplineVal((*args.input)[0].number);
}

void ZMoveOnSplineIf::FindSplineVal(OpaqueCallParameters_t& args)
{
    float value = 0.0f;
    if ((*args.input)[0].value)
        value = movement->FindSplineVal((*args.input)[0].value, (*args.input)[1].number);
    (*args.output)[0] = value;
}

void ZMoveOnSplineIf::MoveToRef(OpaqueCallParameters_t& args)
{
    if ((*args.input)[0].value)
    {
        float value = movement->FindSplineVal((*args.input)[0].value, (*args.input)[1].number);
        movement->MoveToSplineVal(value, (*args.input)[2].value != 0);
    }
}

void ZMoveOnSplineIf::GetSplineVal(OpaqueCallParameters_t& args)
{
    float value = movement->GetSplineVal();
    (*args.output)[0].setFloat(value);
}

void ZMoveOnSplineIf::GetRefToPath(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)movement->GetRefToPath();
}

void ZMoveOnSplineIf::OffsetSplineVal(OpaqueCallParameters_t& args)
{
    float value = movement->OffsetSplineVal((*args.input)[0].number);
    (*args.output)[0].setFloat(value);
}

void ZMoveOnSplineIf::Stop(OpaqueCallParameters_t& args)
{
    float offset = movement->path->DirFactor() *
                   ((*args.input)[0].number / movement->path->PathLength());
    movement->MoveToSplineVal(movement->path->GetSplineVal() + offset, true);
}

void ZMoveOnSplineIf::MoveToSplineVal(OpaqueCallParameters_t& args)
{
    movement->MoveToSplineVal((*args.input)[0].number, (*args.input)[1].value != 0);
}

void ZMoveOnSplineIf::SetPath(OpaqueCallParameters_t& args)
{
    movement->SetPath((*args.input)[0].value, (*args.input)[1].number);
}

void ZMoveOnSplineIf::SetNextPath(OpaqueCallParameters_t& args)
{
    movement->SetNextPath((*args.input)[0].value, (*args.input)[1].number);
}

void ZMoveOnSplineIf::Hide(OpaqueCallParameters_t& args)
{
    movement->Hide((*args.input)[0].value != 0);
}

void ZMoveOnSplineIf::PathLen(OpaqueCallParameters_t& args)
{
    float value = movement->PathLen();
    (*args.output)[0].setFloat(value);
}

void ZMoveOnSplineIf::DieRemove(OpaqueCallParameters_t& args)
{
    if ((*args.input)[0].value)
        movement->DieRemove((*args.input)[0].value, (*args.input)[1].value);
}

void ZMoveOnSplineIf::Resurrect(OpaqueCallParameters_t& args)
{
    movement->Resurrect((*args.input)[0].number);
}

void ZMoveOnSplineIf::GetExitRef(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)movement->GetExitRef();
}

void ZMoveOnSplineIf::GetDeploymentRef(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)movement->GetDeploymentRef();
}

void ZMoveOnSplineIf::GetCurrentSoundSet(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)movement->GetCurrentSoundSet();
}

void ZMoveOnSplineIf::SetMoveSoundParams(OpaqueCallParameters_t& args)
{
    movement->SetMoveSoundParams((*args.input)[0].value, (*args.input)[1].number);
}

void ZMoveOnSplineIf::SetRollingSoundParams(OpaqueCallParameters_t& args)
{
    movement->SetRollingSoundParams((*args.input)[0].value, (*args.input)[1].number);
}

void ZMoveOnSplineIf::StartMoveSound(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = movement->StartMoveSound();
}

void ZMoveOnSplineIf::StartRollingSound(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = movement->StartRollingSound();
}

void ZMoveOnSplineIf::StopMoveSound(OpaqueCallParameters_t&)
{
    movement->StopMoveSound();
}

void ZMoveOnSplineIf::StopRollingSound(OpaqueCallParameters_t&)
{
    movement->StopRollingSound();
}

void ZMoveOnSplineIf::PlayAnimSegment(OpaqueCallParameters_t& args)
{
    movement->PlayAnimSegment((*args.input)[0].getConstStringValue(), (*args.input)[1].number,
                              (*args.input)[2].number, false, (*args.input)[3].number);
}
