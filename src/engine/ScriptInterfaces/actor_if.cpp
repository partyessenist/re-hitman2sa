#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\actor_if.cpp"

#include "engine/ScriptInterfaces/geometry_factory.h"
#include "engine/geomsbase/zprimitive.h"
#include "engine/geomsbase/zgeomfriend.h"
#include "actor_if.h"
#include "engine/system/uprintf.h"
#include "engine/geomsextend/zactor.h"
#include "engine/ScriptInterfaces/animation_calls.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/rootcollision.h"
#include "engine/zstdlib/zbasegeom_prim.h"
#include <string.h>
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/ScriptInterfaces/script_stack.h"

DEFINE_CALL_TABLE(ZActorIf, 50)

ZActorIf::ZActorIf(ZActor* object)
    : ZLinkIf(object), actor(object)
{
    incMapCount();
}

ZActorIf::~ZActorIf() {}

DEFINE_INSTANCE_COUNT(ZActorIf)

DEFINE_GEOMETRY_SERIALIZATION(ZActorIf, ZLinkIf, ZActor, actor)

void ZActorIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZLinkIf::collectOpaqueInfo(buffer);
    buffer.addUniqueName(getTypeName());
}

DEFINE_GEOMETRY_FACTORY(ZActorIf, ZActor)

DEFINE_INSTANCE_METHODS(ZActorIf)

void ZActorIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(UsePathFinder, "UsePathFinder", "", "Int a");
    REGISTER_SCRIPT_CALL(SetPathThightness, "SetPathThightness", "", "Float a");
    REGISTER_SCRIPT_CALL(Die, "Die", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(DieByForce, "DieByForce",
        "", "Float px, Float py, Float pz, Float vx, Float vy, Float vz, Float force, SceneRef ref");
    REGISTER_SCRIPT_CALL(Resurrect, "Resurrect", "", "");
    REGISTER_SCRIPT_CALL(CreateMoveSet, "CreateMoveSet", "", "String s");
    REGISTER_SCRIPT_CALL(ReplaceMove, "ReplaceMove", "", "String msetName, String moveName, AnimHandle animation");
    REGISTER_SCRIPT_CALL(SetActiveMoveSet, "UseMoveSet", "", "String s");
    REGISTER_SCRIPT_CALL(MoveToAbsPosition, "MoveToPosition", "", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(MoveToAbsPositionDir, "MoveToPositionDir",
        "", "Float xPos, Float yPos, Float zPos, Float xDir, Float yDir, Float zDir");
    REGISTER_SCRIPT_CALL(MoveToAbsPositionPitched, "MoveToPositionPitched",
        "", "Float x, Float y, Float z, Float pitch");
    REGISTER_SCRIPT_CALL(MoveToAbsPositionDirPitched, "MoveToPositionDirPitched",
        "", "Float xPos, Float yPos, Float zPos, Float xDir, Float yDir, Float zDir, Float pitch");
    REGISTER_SCRIPT_CALL(MoveToSceneLocation, "MoveToLocation", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(MoveToSceneLocationWithForceToGroundLevel, "MoveToLocationForced", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(BeamToRef, "BeamToRef", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetMoveSpeedMultiplier, "SetMoveSpeedMultiplier", "", "Float a");
    REGISTER_SCRIPT_CALL(SetStopDistance, "SetStopDistance", "", "Float a");
    REGISTER_SCRIPT_CALL(SetMoveSetChangeDistance, "setMoveSetChangeDist", "", "Float distance");
    REGISTER_SCRIPT_CALL(GetDistanceToPathEnd, "GetDistanceToPathEnd", "Float result", "");
    REGISTER_SCRIPT_CALL(Stop, "Stop", "", "");
    REGISTER_SCRIPT_CALL(ShootIntoGround, "ShootIntoGround", "", "Int a");
    REGISTER_SCRIPT_CALL(ShootIntoWater, "ShootIntoWater", "", "Int a");
    REGISTER_SCRIPT_CALL(ShootIntoDynamic, "ShootIntoDynamic", "", "Int enabled");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetInitialRefPos, "GetInitialRefPos", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(EnableMovePool, "EnableMovePool", "", "");
    REGISTER_SCRIPT_CALL(DisableMovePool, "DisableMovePool", "", "");
    REGISTER_SCRIPT_CALL(LookAt, "LookAt", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetActorSoundSet, "GetActorSoundSet", "SoundSetRef result", "");
    REGISTER_SCRIPT_CALL(GetActorVoicePitch, "GetActorVoicePitch", "Int lVoicePitch", "");
    REGISTER_SCRIPT_CALL(AddClothesSound, "AddClothesSound", "", "Int bAdd");
    REGISTER_SCRIPT_CALL(SetWeightRadius, "SetWeightAndRadius", "", "Float weight, Float radius");
    REGISTER_SCRIPT_CALL(SetVisRangeSpeed, "SetVisRangeSpeed", "", "Float VisRange, Float VisSpeed");
    REGISTER_SCRIPT_CALL(SetVisLightMultiplier, "SetVisLightMultiplier", "", "Float a");
    REGISTER_SCRIPT_CALL(PlaceInMovingGroup, "PlaceInMovingGroup",
        "SceneRef result", "SceneRef group, SceneRef target, Int handleShootIntoGround");
    REGISTER_SCRIPT_CALL(RemoveFromMovingGroup, "RemoveFromMovingGroup",
        "SceneRef result", "SceneRef group, SceneRef target, Int handleShootIntoGround");
    REGISTER_SCRIPT_CALL(GiveRoomHint, "GiveRoomHint", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(SetStatusString, "SetStatusString", "", "String s");

    methods.registerCalls = false;
    ZLinkIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(ZActorIf, ZLinkIf)

void ZActorIf::CreateMoveSet(OpaqueCallParameters_t&)
{
    ModuleDebugBreak();
}

void ZActorIf::ReplaceMove(OpaqueCallParameters_t& args)
{
    const char* set = (*args.input)[0].getConstStringValue();
    const char* type = (*args.input)[1].getConstStringValue();
    int handle = (*args.input)[2].value;
    if (handle >= 0)
    {
        AnimHeader* anim = PackedAnim(handle);
        unsigned int id = 0;
        if (!stricmp(set, "Walk"))
            id = ZActor::SMoveSet::Walk;
        else if (!stricmp(set, "Run"))
            id = ZActor::SMoveSet::Run;
        else if (!stricmp(set, "User0"))
            id = ZActor::SMoveSet::User0;
        else if (!stricmp(set, "User1"))
            id = ZActor::SMoveSet::User1;
        unsigned int offset = actor->GetAnimOffset(anim);
        unsigned int move = actor->GetMoveTypeId(type);
        actor->ReplaceMove(id, move, offset, actor->GetMoveFlags(move));
    }
}

void ZActorIf::SetActiveMoveSet(OpaqueCallParameters_t& args)
{
    actor->SetActiveMoveSet(actor->GetMoveSetId((*args.input)[0].getConstStringValue()));
}

void ZActorIf::SetWeightRadius(OpaqueCallParameters_t& args)
{
    actor->m_weight = (*args.input)[0].number;
    actor->m_radius = (*args.input)[1].number;
}

inline void ZActorIf::SendVisibilityCommand(OpaqueCallParameters_t& args, const char* message, int line)
{
    struct { unsigned int ref; float value; } data;
    data.ref = g_pSysInterface->m_engine->GeomPtrToRef(actor);
    data.value = (*args.input)[0].number;
    actor->SendCommand(g_pSysInterface->m_engine->GeomRefToPtr(actor->m_actorList),
        REH2_REGISTER_MESSAGE(message, line), &data);
}

void ZActorIf::SetVisRangeSpeed(OpaqueCallParameters_t& args)
{
    SendVisibilityCommand(args, "Msg_SetVisRange", 252);
}

void ZActorIf::SetVisLightMultiplier(OpaqueCallParameters_t& args)
{
    SendVisibilityCommand(args, "Msg_SetVisLightMultiplier", 265);
}

void ZActorIf::UsePathFinder(OpaqueCallParameters_t& args)
{
    actor->m_usePathFinder = (*args.input)[0].value != 0;
}

void ZActorIf::SetPathThightness(OpaqueCallParameters_t& args)
{
    actor->m_pathTightness = (*args.input)[0].number;
}

inline void ZActorIf::SetPitchedSpeed(float speed)
{
    speed = speed < 0.1f ? 0.1f : speed > 10.0f ? 10.0f : speed;
    actor->SetMoveSpeedMultiplier(speed);
    actor->m_baseMove = 0;
}

inline void ZActorIf::FindPathTo(float* end, float* direction)
{
    float start[3];
    actor->GetMoveFromPos(start);
    actor->SetEndDir(direction);
    actor->FindPath(start, end);
}

void ZActorIf::MoveToAbsPosition(OpaqueCallParameters_t& args)
{
    float end[3];
    REH2_READ_INPUT_VECTOR(end, args, 0);
    actor->SetMoveSpeedMultiplier(1.0f);
    FindPathTo(end, 0);
}

void ZActorIf::MoveToAbsPositionDir(OpaqueCallParameters_t& args)
{
    float end[3], direction[3];
    REH2_READ_INPUT_VECTOR(end, args, 0);
    REH2_READ_INPUT_VECTOR(direction, args, 3);
    actor->SetMoveSpeedMultiplier(1.0f);
    FindPathTo(end, direction);
}

void ZActorIf::MoveToAbsPositionPitched(OpaqueCallParameters_t& args)
{
    float end[3];
    REH2_READ_INPUT_VECTOR(end, args, 0);
    SetPitchedSpeed((*args.input)[3].number);
    FindPathTo(end, 0);
}

void ZActorIf::MoveToAbsPositionDirPitched(OpaqueCallParameters_t& args)
{
    float end[3], direction[3];
    REH2_READ_INPUT_VECTOR(end, args, 0);
    REH2_READ_INPUT_VECTOR(direction, args, 3);
    SetPitchedSpeed((*args.input)[6].number);
    FindPathTo(end, direction);
}

void ZActorIf::calcPositionInBox(ZGEOM* target, float* matrix, float* pos)
{
    float size[3], side[3], forward[3];
    vcpy(size, target->m_pBaseGeom->Size());
    vcpy(side, matrix + 6);
    vcpy(forward, matrix);
    float x = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 379) - 0.5f) * size[0] * 2.0f;
    float z = (g_pSysInterface->FRand(REH2_SOURCE_FILE, 380) - 0.5f) * size[2] * 2.0f;
    vaddscalar(pos, side, x);
    vaddscalar(pos, forward, z);
}

inline void ZActorIf::GetSceneTransform(ZGEOM* target, float* matrix, float* pos)
{
    target->GetRootTM(matrix, pos);
    if (target->IsDerivedFrom(ZBoxPrimitive::TypeID))
        calcPositionInBox(target, matrix, pos);
}

inline void ZActorIf::MoveToSceneTransform(float* matrix, float* pos)
{
    actor->SetMoveSpeedMultiplier(1.0f);
    vneg(matrix);
    actor->MoveToPosition(pos, matrix);
}

// On lookup failure the three callbacks construct the same pair on PS2.
// VC6 keeps Parent() but eliminates the unused name and type loads.
void ZActorIf::MoveToSceneLocation(OpaqueCallParameters_t& args)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (target)
    {
        float matrix[9], pos[3];
        GetSceneTransform(target, matrix, pos);
        MoveToSceneTransform(matrix, pos);
    }
    else
    {
        ZGeomFriend parent(actor->Parent());
        REH2_UPRINTF("WARNING: Error in MoveToSceneLocation() for %s: Target geom is NULL", parent.m_pName);
    }
}

void ZActorIf::MoveToSceneLocationWithForceToGroundLevel(OpaqueCallParameters_t& args)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (target)
    {
        float matrix[9], pos[3];
        GetSceneTransform(target, matrix, pos);
        COLI coli;
        vcpy(coli.lp, pos);
        vset(coli.ln, 0.0f, -10000.0f, 0.0f);
        CheckRootLine(coli);
        vcpy(pos, coli.cp);
        MoveToSceneTransform(matrix, pos);
    }
    else
    {
        ZGeomFriend parent(actor->Parent());
        REH2_UPRINTF("WARNING: Error in MoveToSceneLocation() for %s: Target geom is NULL", parent.m_pName);
    }
}

void ZActorIf::BeamToRef(OpaqueCallParameters_t& args)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (target)
    {
        float matrix[9], pos[3];
        GetSceneTransform(target, matrix, pos);
        actor->MoveToMatPos(matrix, pos);
    }
    else
    {
        ZGeomFriend parent(actor->Parent());
        REH2_UPRINTF_ONCE("WARNING: Error in BeamToRef() for %s: Target geom is NULL", parent.m_pName);
    }
}

void ZActorIf::SetMoveSpeedMultiplier(OpaqueCallParameters_t& args)
{
    actor->SetMoveSpeedMultiplier((*args.input)[0].number);
}

void ZActorIf::SetStopDistance(OpaqueCallParameters_t& args)
{
    actor->SetStopDistance((*args.input)[0].number * 100.0f);
}

void ZActorIf::SetMoveSetChangeDistance(OpaqueCallParameters_t& args)
{
    actor->SetMoveSetChangeDistance((*args.input)[0].number * 100.0f);
}

void ZActorIf::GetDistanceToPathEnd(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = actor->GetDistanceToPathEnd();
}

void ZActorIf::Stop(OpaqueCallParameters_t&)
{
    actor->RemovePath(ZActor::PathCanceled);
}

void ZActorIf::LookAt(OpaqueCallParameters_t& args)
{
    actor->LookAt((*args.input)[0].value);
}

void ZActorIf::ShootIntoGround(OpaqueCallParameters_t& args)
{
    actor->m_shootIntoGround = (*args.input)[0].value != 0;
}

void ZActorIf::ShootIntoDynamic(OpaqueCallParameters_t& args)
{
    actor->m_shootIntoDynamic = (*args.input)[0].value != 0;
}

void ZActorIf::ShootIntoWater(OpaqueCallParameters_t& args)
{
    if ((*args.input)[0].value)
        actor->m_groundFlags |= GeomCollision::Coli3;
    else
        actor->m_groundFlags &= ~GeomCollision::Coli3;
}

void ZActorIf::GetInitialRefPos(OpaqueCallParameters_t& args)
{
    REF ref = actor->GetInitialRefPos();
    (*args.output)[0].setInt(ref);
}

void ZActorIf::Die(OpaqueCallParameters_t&)
{
    actor->Die();
}

void ZActorIf::GiveRoomHint(OpaqueCallParameters_t& args)
{
    ZGEOM* room = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    if (room && room->IsDerivedFrom(ZROOM::TypeID))
    {
        ZBaseGeom* geom = actor->m_pBaseGeom;
        if (geom->Control() & BaseGeomControl::HasDynamicParent)
            geom = geom->GetDynamicParent();
        geom->SetMainRoom((ZROOM*)room);
        g_pSysInterface->m_engine->GetEngineGeomControl()->GeomMoved(geom);
    }
}

void ZActorIf::DieByForce(OpaqueCallParameters_t& args)
{
    float pos[3], dir[3];
    REH2_READ_INPUT_VECTOR(pos, args, 0);
    REH2_READ_INPUT_VECTOR(dir, args, 3);
    actor->DieByForce(pos, dir, (*args.input)[6].number, (*args.input)[7].value);
}

void ZActorIf::Resurrect(OpaqueCallParameters_t&)
{
    actor->Resurrect();
}

void ZActorIf::SetStatusString(OpaqueCallParameters_t& args)
{
    actor->m_status = (*args.input)[0].getConstStringValue();
}

void ZActorIf::EnableMovePool(OpaqueCallParameters_t&)
{
    actor->EnableMovePool(true);
}

void ZActorIf::DisableMovePool(OpaqueCallParameters_t&)
{
    actor->EnableMovePool(false);
}

inline void ZActorIf::CopyTransform(ZGEOM* target)
{
    float matrix[9], pos[3];
    target->GetRootTM(matrix, pos);
    actor->SetRootTM(matrix, pos);
}

void ZActorIf::PlaceInMovingGroup(OpaqueCallParameters_t& args)
{
    ZGROUP* group = (ZGROUP*)g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    bool ground = (*args.input)[2].value != 0;
    ZGEOM* parent = actor->Parent();
    ZGEOM* previous = parent->Parent();
    if (ground)
        actor->m_shootIntoGround = false;
    parent->m_pBaseGeom->MakeDynamic(false);
    group->AttachGeom(parent, false, true);
    actor->EnableMovePool(false);
    CopyTransform(target);
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(previous);
    (*args.output)[0].setInt(ref);
}

void ZActorIf::RemoveFromMovingGroup(OpaqueCallParameters_t& args)
{
    ZGROUP* group = (ZGROUP*)g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[0].value);
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    bool ground = (*args.input)[2].value != 0;
    ZGEOM* parent = actor->Parent();
    ZGEOM* previous = parent->Parent();
    group->AttachGeom(parent, false, true);
    parent->m_pBaseGeom->MakeDynamic(true);
    parent->m_pBaseGeom->SetAutoRoomAssign(true);
    if (ground)
        actor->m_shootIntoGround = true;
    actor->EnableMovePool(true);
    CopyTransform(target);
    (*args.output)[0] = (int)g_pSysInterface->m_engine->GeomPtrToRef(previous);
}

void ZActorIf::GetActorSoundSet(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = actor->GetActorSoundSet();
}

void ZActorIf::GetActorVoicePitch(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = actor->GetActorVoicePitch();
}

void ZActorIf::AddClothesSound(OpaqueCallParameters_t& args)
{
    actor->SetClothesSound((*args.input)[0].value != 0);
}
