#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\_HM2_interfaces\\Boid_if.cpp"

#include "engine/ScriptInterfaces/geometry_factory.h"
#include "Boid_if.h"
#include "hitman2/characters/Boid.h"
#include "engine/ScriptInterfaces/animation_calls.h"
#include "engine/zstdlib/ccom.h"

DEFINE_CALL_TABLE(ZBoidIf, 50)

ZBoidIf::ZBoidIf(ZBoid* object)
    : ZGeomIf((ZGEOM*)object), boid(object)
{
    incMapCount();
}

ZBoidIf::~ZBoidIf() {}

DEFINE_GEOMETRY_SERIALIZATION(ZBoidIf, ZGeomIf, ZBoid, boid)

void ZBoidIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZGeomIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

DEFINE_COUNTED_GEOMETRY_FACTORY(ZBoidIf, ZBoid)

DEFINE_INSTANCE_METHODS(ZBoidIf)

void ZBoidIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(SetSpeed, "SetSpeed", "", "Float a");
    REGISTER_SCRIPT_CALL(SetMinMaxForce, "SetMinMaxForce", "", "Float min, Float max");
    REGISTER_SCRIPT_CALL(SetMinMaxSpeed, "SetMinMaxSpeed", "", "Float min, Float max");
    REGISTER_SCRIPT_CALL(SetMass, "SetMass", "", "Float a");
    REGISTER_SCRIPT_CALL(SetForceConstraint, "SetForceConstraint", "", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(SetUpVector, "SetUpVector", "", "Float x, Float y, Float z");  // Inferred script name.
    REGISTER_SCRIPT_CALL(SetVisionRangeAndAngle, "SetVisionRangeAndAngle", "", "Float range, Float angle");
    REGISTER_SCRIPT_CALL(SetPos, "SetPos", "", "Float x, Float y, Float z");  // Inferred script name.
    REGISTER_SCRIPT_CALL(ApplyConstantForce, "ApplyConstantForce", "", "Float x, Float y, Float z, Int OnOff");
    REGISTER_SCRIPT_CALL(EnableBanking, "EnableBanking", "", "Int a");
    REGISTER_SCRIPT_CALL(UpdateLocalSpace, "UpdateLocalSpace", "", "Int a");
    REGISTER_SCRIPT_CALL(ShootIntoGround, "ShootIntoGround", "", "");
    REGISTER_SCRIPT_CALL(UsePriorities, "UsePriorities", "", "Int enabled");  // Inferred script name.
    REGISTER_SCRIPT_CALL(DisableBoid, "DisableBoid", "", "");
    REGISTER_SCRIPT_CALL(IgnoreBoid, "IgnoreBoid", "", "");
    REGISTER_SCRIPT_CALL(GetBoidSoundSet, "GetBoidSoundSet", "SoundSetRef result", "");
    REGISTER_SCRIPT_CALL(getAnimHandle, "getAnimHandle", "AnimHandle result", "String name");
    REGISTER_SCRIPT_CALL(PlayAnim, "PlayAnim", "Int animId", "AnimHandle animation");
    REGISTER_SCRIPT_CALL(PlayAnimLoop, "PlayAnimLoop", "Int animId", "AnimHandle animation");
    REGISTER_SCRIPT_CALL(PlayAnimSegment, "PlayAnimSegment",
        "Int animId", "AnimHandle animation, Int mode, Float from, Float to, Float speed");
    REGISTER_SCRIPT_CALL(DisableAllBehaviors, "DisableAllBehaviors", "", "");
    REGISTER_SCRIPT_CALL(EnableFleeBehavior, "EnableFleeBehavior", "", "SceneRef ref, Float threshold, Int OnOff");
    REGISTER_SCRIPT_CALL(EnableWander2DBehavior, "EnableWander2DBehavior",
        "", "Float dtheta, Float radius, Float offsetX, Float offsetZ, Int OnOff");
    REGISTER_SCRIPT_CALL(EnableSeparationBehavior, "EnableSeparationBehavior",
        "", "Float separationDistance, Int OnOff");
    REGISTER_SCRIPT_CALL(EnableCohesionBehavior, "EnableCohesionBehavior", "", "Int a");
    REGISTER_SCRIPT_CALL(EnableAllignmentBehavior, "EnableAllignmentBehavior", "", "Int a");
    REGISTER_SCRIPT_CALL(EnableFallBehavior, "EnableFallBehavior", "", "Float x, Float y, Float z, Int weight");
    REGISTER_SCRIPT_CALL(EnableStayInBoxBehavior, "EnableStayInBoxBehavior", "", "SceneRef ref, Int OnOff");
    REGISTER_SCRIPT_CALL(EnableFollowWaypointsBehavior, "EnableFollowWaypointsBehavior",
        "", "SceneRef path, Float range, Int mode, Int weight");
    REGISTER_SCRIPT_CALL(SetBloodAmount, "SetBloodAmount", "", "Float a");
    REGISTER_SCRIPT_CALL(PlayBoidSound, "PlayBoidSound", "SoundRef result", "String name, Int pitch");

    methods.registerCalls = false;
    ZGeomIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(ZBoidIf, ZGeomIf)

void ZBoidIf::GetBoidSoundSet(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = boid->GetBoidSoundSet();
}

void ZBoidIf::DisableBoid(OpaqueCallParameters_t& args)
{
    boid->DisableBoid();
}

void ZBoidIf::IgnoreBoid(OpaqueCallParameters_t& args)
{
    boid->m_flockEnabled = 0;
}

void ZBoidIf::SetSpeed(OpaqueCallParameters_t& args)
{
    boid->m_speed = (*args.input)[0].getFloat();
}

void ZBoidIf::SetMinMaxForce(OpaqueCallParameters_t& args)
{
    boid->SetMinMaxForce((*args.input)[0], (*args.input)[1]);
}

void ZBoidIf::SetMinMaxSpeed(OpaqueCallParameters_t& args)
{
    boid->SetMinMaxSpeed((*args.input)[0], (*args.input)[1]);
}

void ZBoidIf::SetMass(OpaqueCallParameters_t& args)
{
    boid->m_mass = (*args.input)[0];
}

void ZBoidIf::SetPos(OpaqueCallParameters_t& args)
{
    boid->SetPos((*args.input)[0], (*args.input)[1], (*args.input)[2]);
}

void ZBoidIf::SetForceConstraint(OpaqueCallParameters_t& args)
{
    boid->SetForceConstraint((*args.input)[0], (*args.input)[1], (*args.input)[2]);
}

void ZBoidIf::SetUpVector(OpaqueCallParameters_t& args)
{
    boid->SetUpVector((*args.input)[0], (*args.input)[1], (*args.input)[2]);
}

void ZBoidIf::ApplyConstantForce(OpaqueCallParameters_t& args)
{
    boid->ApplyConstantForce((*args.input)[0], (*args.input)[1],
        (*args.input)[2], (*args.input)[3].value != 0);
}

void ZBoidIf::SetVisionRangeAndAngle(OpaqueCallParameters_t& args)
{
    boid->SetVisionRangeAndAngle((*args.input)[0], (*args.input)[1]);
}

void ZBoidIf::EnableBanking(OpaqueCallParameters_t& args)
{
    boid->m_banking = (*args.input)[0].value != 0;
}

void ZBoidIf::UpdateLocalSpace(OpaqueCallParameters_t& args)
{
    boid->m_updateLocalSpace = (*args.input)[0].value != 0;
}

void ZBoidIf::ShootIntoGround(OpaqueCallParameters_t& args)
{
    boid->ShootIntoGround();
}

void ZBoidIf::UsePriorities(OpaqueCallParameters_t& args)
{
    boid->m_usePriorities = (*args.input)[0].value != 0;
}

void ZBoidIf::DisableAllBehaviors(OpaqueCallParameters_t& args)
{
    boid->DisableAllBehaviors();
}

void ZBoidIf::EnableFleeBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableFlee((*args.input)[0].value, (*args.input)[1], (*args.input)[2]);
}

void ZBoidIf::EnableWander2DBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableWander2D((*args.input)[0], (*args.input)[1],
        (*args.input)[2], (*args.input)[3], (*args.input)[4]);
}

void ZBoidIf::EnableSeparationBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableSeparation((*args.input)[0], (*args.input)[1]);
}

void ZBoidIf::EnableCohesionBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableCohesion((*args.input)[0]);
}

void ZBoidIf::EnableAllignmentBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableAllignment((*args.input)[0]);
}

void ZBoidIf::EnableFallBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableFall((*args.input)[0], (*args.input)[1], (*args.input)[2], (*args.input)[3]);
}

void ZBoidIf::EnableStayInBoxBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableStayInBox((*args.input)[0].value, (*args.input)[1]);
}

void ZBoidIf::EnableFollowWaypointsBehavior(OpaqueCallParameters_t& args)
{
    boid->EnableFollowWaypoints((*args.input)[0].value, (*args.input)[1],
        (*args.input)[2], (*args.input)[3]);
}

AnimHeader* ZBoidIf::getAnimHeader(const char* name)
{
    return FindAnimHeader(boid, name);
}

void ZBoidIf::getAnimHandle(OpaqueCallParameters_t& args)
{
    AnimHeader* header = getAnimHeader((*args.input)[0].getConstStringValue());
    if (!header)
        (*args.output)[0] = -1;
    else
    {
        (*args.output)[0] = PackedAnimOffset(header);
        // SLUS 0x2148d8 rechecks the header after writing the valid handle.
        // VC6 removes the unreachable animation and object name diagnostics.
        if (!header)
        {
            if (ZAnimFilePack* main = boid->ZLNKOBJ::GetAnimFile())
                main->GetAnimFileName();
            if (ZAnimFilePack* extra = boid->ZLNKOBJ::GetExAnimFile())
                extra->GetAnimFileName();
            (*args.input)[0].getConstStringValue();
            (char*)boid->CalcTotalName(true);
        }
    }
}

// Script handles are byte offsets into the packed animation file.
void ZBoidIf::PlayAnim(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle >= 0)
    {
        (*args.output)[0] = PlayAnimSegment(PackedAnim(handle), 0, 0.0f, -1.0f, 0.0f, 1.0f);
    }
}

void ZBoidIf::PlayAnimLoop(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle >= 0)
    {
        (*args.output)[0] = PlayAnimSegment(PackedAnim(handle), 1, 0.0f, -1.0f, 0.0f, 1.0f);
    }
}

void ZBoidIf::PlayAnimSegment(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle >= 0)
    {
        AnimHeader* header = PackedAnim(handle);
        (*args.output)[0] = PlayAnimSegment(header, (*args.input)[1].value,
            (*args.input)[2].number, (*args.input)[3].number, (*args.input)[4].number, 1.0f);
    }
}

int ZBoidIf::PlayAnimSegment(AnimHeader* header, unsigned int flags, float start,
                            float end, float blend, float speed)
{
    // The third real parameter is unused on both platforms.
    if (header)
    {
        int mode = ScriptAnimMode(flags);
        ZBoneAnim* anim = boid->ActivateAnimSegment(header, mode, start, end, speed);
        if (anim)
            return anim->m_animID;
    }
    CCom message;
    message.SetVal("lAnimID", 0);
    boid->SendCommand(REH2_REGISTER_MESSAGE("LNKANIMEND", 456), &message, 0);
    return 0;
}

void ZBoidIf::SetBloodAmount(OpaqueCallParameters_t& args)
{
    boid->SetBloodAmount((*args.input)[0]);
}

void ZBoidIf::PlayBoidSound(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = boid->PlayBoidSound((*args.input)[0].object->getConstStringValue(), (*args.input)[1]);
}
