#include "engine/ScriptInterfaces/geometry_factory.h"
#include "guardarbiter_if.h"
#include "engine/geomsextend/zactionarbiter.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/zstdlib/zmath_inline.h"

DEFINE_CALL_TABLE(CGuardArbiter_if, 50)

CGuardArbiter_if::CGuardArbiter_if(ZActionArbiter* object)
    : ZGeomIf(object), arbiter(object)
{
    incMapCount();
}

CGuardArbiter_if::~CGuardArbiter_if() {}

DEFINE_GEOMETRY_SERIALIZATION(CGuardArbiter_if, ZGeomIf, ZActionArbiter, arbiter)

void CGuardArbiter_if::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZGeomIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

DEFINE_COUNTED_GEOMETRY_FACTORY(CGuardArbiter_if, ZActionArbiter)

DEFINE_INSTANCE_METHODS(CGuardArbiter_if)

void CGuardArbiter_if::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(Reset, "Reset", "", "");
    REGISTER_SCRIPT_CALL(BroadCastTarget, "BroadCastTarget", "", "SceneRef source, SceneRef target, String name");
    REGISTER_SCRIPT_CALL(BroadCastTargetMsg, "BroadCastTargetMsg",
        "", "SceneRef source, SceneRef target, String name, String message");
    REGISTER_SCRIPT_CALL(CharacterDied, "CharacterDied", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(AttackingTarget, "AttackingTarget", "", "SceneRef source, SceneRef target, String name");
    REGISTER_SCRIPT_CALL(StandDown, "StandDown", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(ApproachCrimeScene, "ApproachCrimeScene",
        "Int a", "SceneRef ref, Int iType, Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(BroadcastMessage, "BroadcastMessage", "", "SceneRef ref, String szMessage");
    REGISTER_SCRIPT_CALL(BroadcastMessage_i, "BroadcastMessage_i",
        "", "SceneRef source, String message, Int value");
    REGISTER_SCRIPT_CALL(BroadcastMessagePos, "BroadcastMessagePos",
        "", "SceneRef ref, String szMessage, Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(BroadcastMessageRef, "BroadcastMessageRef",
        "", "SceneRef source, String message, SceneRef ref");
    REGISTER_SCRIPT_CALL(BroadcastMessageClosestN, "BroadcastMessageClosestN",
        "", "SceneRef ref, String szMessage, Int iNumber");
    REGISTER_SCRIPT_CALL(BroadcastMessageClosestNRef, "BroadcastMessageClosestNToRef",
        "", "SceneRef source, SceneRef ref, String message, Int count");
    REGISTER_SCRIPT_CALL(BroadcastMessageClosestNRef_i, "BroadcastMessageClosestNToRef_i",
        "", "SceneRef source, SceneRef ref, String message, Int count, Int value");
    REGISTER_SCRIPT_CALL(SetSharedRef, "SetSharedRef", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetSharedRef, "GetSharedRef", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(QueryAttackTarget, "QueryAttackTarget", "Int result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetArbiterTarget, "SetArbiterTarget",
        "", "SceneRef source, SceneRef target, String name");
    REGISTER_SCRIPT_CALL(UpdateArbiterAttackTime, "UpdateAttackTime", "", "");

    methods.registerCalls = false;
    ZGeomIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(CGuardArbiter_if, ZGeomIf)

static inline void ReadTarget(OpaqueCallParameters_t& args, ZActionArbiter::STarget& target)
{
    target.source = (int)(*args.input)[0];
    target.target = (int)(*args.input)[1];
    target.name = (*args.input)[2].object->getConstStringValue();
}

void CGuardArbiter_if::Reset(OpaqueCallParameters_t& args)
{
    arbiter->Reset();
}

void CGuardArbiter_if::BroadCastTarget(OpaqueCallParameters_t& args)
{
    ZActionArbiter::STarget target;
    ReadTarget(args, target);
    arbiter->BroadcastTarget(&target);
}

void CGuardArbiter_if::BroadCastTargetMsg(OpaqueCallParameters_t& args)
{
    ZActionArbiter::STarget target;
    ReadTarget(args, target);
    arbiter->BroadcastTargetMsg(&target, (*args.input)[3].object->getConstStringValue());
}

void CGuardArbiter_if::AttackingTarget(OpaqueCallParameters_t& args)
{
    ZActionArbiter::STarget target;
    ReadTarget(args, target);
    arbiter->AttackingTarget(&target);
}

void CGuardArbiter_if::SetArbiterTarget(OpaqueCallParameters_t& args)
{
    ZActionArbiter::STarget target;
    ReadTarget(args, target);
    arbiter->SetArbiterTarget(&target);
}

void CGuardArbiter_if::UpdateArbiterAttackTime(OpaqueCallParameters_t& args)
{
    arbiter->m_target.time = g_pSysInterface->m_frameTime;
}

void CGuardArbiter_if::QueryAttackTarget(OpaqueCallParameters_t& args)
{
    int result = arbiter->QueryAttackTarget((*args.input)[0]);
    (*args.output)[0] = result;
}

void CGuardArbiter_if::CharacterDied(OpaqueCallParameters_t& args)
{
    arbiter->ResetSingle((*args.input)[0]);
}

void CGuardArbiter_if::StandDown(OpaqueCallParameters_t& args)
{
    arbiter->ResetSingle((*args.input)[0]);
}

void CGuardArbiter_if::ApproachCrimeScene(OpaqueCallParameters_t& args)
{
    ZActionArbiter::CrimeSceneInfo info;
    info.first = (*args.input)[0];
    info.second = (*args.input)[1];
    info.position[0] = (*args.input)[2];
    info.position[1] = (*args.input)[3];
    info.position[2] = (*args.input)[4];
    WriteInt((*args.output)[0], arbiter->ApproachCrimeScene(&info));
}

void CGuardArbiter_if::BroadcastMessage(OpaqueCallParameters_t& args)
{
    OpaqueType_t* message = (*args.input)[1].object;
    int source = (*args.input)[0];
    arbiter->BroadcastMessage(source, message->getConstStringValue());
}

void CGuardArbiter_if::BroadcastMessagePos(OpaqueCallParameters_t& args)
{
    float position[3];
    vset(position, (float)(*args.input)[2], (float)(*args.input)[3], (float)(*args.input)[4]);
    OpaqueType_t* message = (*args.input)[1].object;
    int source = (*args.input)[0];
    arbiter->BroadcastMessagePos(source, message->getConstStringValue(), position);
}

void CGuardArbiter_if::BroadcastMessageClosestN(OpaqueCallParameters_t& args)
{
    int count = (*args.input)[2];
    OpaqueType_t* message = (*args.input)[1].object;
    int source = (*args.input)[0];
    arbiter->BroadcastMessageClosestN(source, message->getConstStringValue(), count);
}

void CGuardArbiter_if::BroadcastMessageClosestNRef(OpaqueCallParameters_t& args)
{
    int count = (*args.input)[3];
    OpaqueType_t* message = (*args.input)[2].object;
    int ref = (*args.input)[1];
    int source = (*args.input)[0];
    arbiter->BroadcastMessageClosestNToRef(source, ref, message->getConstStringValue(), count);
}

void CGuardArbiter_if::BroadcastMessageClosestNRef_i(OpaqueCallParameters_t& args)
{
    int value = (*args.input)[4];
    int count = (*args.input)[3];
    OpaqueType_t* message = (*args.input)[2].object;
    int ref = (*args.input)[1];
    int source = (*args.input)[0];
    arbiter->BroadcastMessageClosestNToRef_i(source, ref, message->getConstStringValue(), count, value);
}

void CGuardArbiter_if::SetSharedRef(OpaqueCallParameters_t& args)
{
    arbiter->SetSharedRef((int)(*args.input)[0]);
}

void CGuardArbiter_if::GetSharedRef(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)arbiter->GetSharedRef();
}

void CGuardArbiter_if::BroadcastMessageRef(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[2];
    OpaqueType_t* message = (*args.input)[1].object;
    int source = (*args.input)[0];
    arbiter->BroadcastMessageRef(source, message->getConstStringValue(), ref);
}

void CGuardArbiter_if::BroadcastMessage_i(OpaqueCallParameters_t& args)
{
    int value = (*args.input)[2];
    OpaqueType_t* message = (*args.input)[1].object;
    int source = (*args.input)[0];
    arbiter->BroadcastMessage_i(source, message->getConstStringValue(), value);
}
