#define REH2_SOURCE_FILE "Z:\\code\\engine\\shared\\vehicles\\vehicle.cpp"

#include "engine/shared/vehicles/vehicle.h"
#include "engine/shared/vehicles/vehicleevents.h"
#include "engine/shared/moveutils/movealongpath.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/audio/soundset_inline.h"
#include "engine/geomsbase/zlist.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/geomsextend/zlnkwhands.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZVehicle_ClassInfo("ZVehicle", sizeof(ZVehicle), "ZMoveOnSpline", ZVehicle::TypeID, 0, 0,
    ZGEOMAllocator<ZVehicle>::AllocOne);

ZVehicle::ZVehicle(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZMoveOnSpline(info, name, base),
      nearFilter(8, 3.0f), lastCallFilter(8, 3.0f), hitFilter(4, 3.0f)
{
    turnDirMode = 0;
    msgVehicleTempStop = REH2_REGISTER_MESSAGE("VehicleTempStop", 27);
    msgVehicleContinue = REH2_REGISTER_MESSAGE("VehicleContinue", 28);
    msgScriptEvent = REH2_REGISTER_MESSAGE("ScriptEvent", 29);
    msgMoveModify = REH2_REGISTER_MESSAGE("MSG_MOVEMODIFY", 30);
    msgOpenVehicleDoor = REH2_REGISTER_MESSAGE("OpenVehicleDoor", 31);
    msgCloseVehicleDoor = REH2_REGISTER_MESSAGE("CloseVehicleDoor", 32);
    msgOpenDoorStartFrame = REH2_REGISTER_MESSAGE("OpenDoorStartFrameNo", 33);
    msgCloseDoorEndFrame = REH2_REGISTER_MESSAGE("CloseDoorEndFrameNo", 34);
    useWarnSystem = true;
    tempStopTime = 0.0f;
    warnTime = 3.5f;
    msgRocketHit = REH2_REGISTER_MESSAGE("SE_RocketHit", 43);
    firstObject = 0;
    firstAdditional = 0;
    refAdditional = 0;
    soundOpen = 0;
    soundClose = 0;
    openDoorStartFrame = 0;
    closeDoorEndFrame = 0;
    minDistToObjectInFront = 1.0e38f;
}

bool ZVehicle::Save(ZSaveGame* game)
{
    if (!ZMoveOnSpline::Save(game))
        return false;
    game->Add(&turnDirMode, sizeof(turnDirMode));
    *game << size;
    *game << sizeModified;
    *game << tempStopTime;
    *game << refAdditional;
    *game << useWarnSystem;
    return true;
}

bool ZVehicle::Load(ZLoadGame* game)
{
    if (!ZMoveOnSpline::Load(game))
        return false;
    game->Get(&turnDirMode, sizeof(turnDirMode));
    *game >> size;
    *game >> sizeModified;
    *game >> tempStopTime;
    *game >> refAdditional;
    *game >> useWarnSystem;
    return true;
}

void ZVehicle::Load2()
{
    ZMoveOnSpline::Load2();
}

void ZVehicle::CopyDataBlock(DBLK* block)
{
    ZMoveOnSpline::CopyDataBlock(block);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&refAdditional, 1);
    block->NextBlock();
}

void ZVehicle::ClassInit()
{
    ZMoveOnSpline::ClassInit();
    m_pBaseGeom->GetSize(size);
    m_pBaseGeom->GetSize(sizeModified);
    sizeModified[0] += 100.0f;
    sizeModified[1] += 100.0f;
    sizeModified[2] += 200.0f;
    if (g_pSysInterface->m_sound)
    {
        soundOpen = FindSoundSetMember(soundSet, "*Open*");
        soundClose = FindSoundSetMember(soundSet, "*Close*");
    }
}

void ZVehicle::ClassInit2()
{
    ZMoveOnSpline::ClassInit2();
}

inline void ZVehicle::PlayDoorSounds(const char* name, bool opening)
{
    ZGEOM* door = FindGeom(name, 0);
    if (!door)
    {
        char fullName[256];
        strcpy(fullName, "Car_Body\\");
        strcat(fullName, name);
        door = FindGeom(fullName, 0);
    }
    if (door)
    {
        unsigned int ref = static_cast<ZGROUP*>(door->Parent())->AddSound3d(
            door->m_pBaseGeom->Mat(), door->m_pBaseGeom->Pos(), soundOpen, 0, 0, 0);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
            sound->m_delay = (openDoorStartFrame * 40) * 0.001f;
        if (opening || closeDoorEndFrame)
        {
            ref = static_cast<ZGROUP*>(door->Parent())->AddSound3d(
                door->m_pBaseGeom->Mat(), door->m_pBaseGeom->Pos(), soundClose, 0, 0, 0);
            sound = REH2_RESOLVE_SOUND(ref);
            if (sound)
                sound->m_delay = (closeDoorEndFrame * 40) * 0.001f;
        }
    }
}

int ZVehicle::ClassCommand(unsigned short command, void* data)
{
    if (command == msgVehicleTempStop)
    {
        struct TempStop
        {
            unsigned int ref;
            float deceleration;
            float duration;
        };
        TempStop* stop = static_cast<TempStop*>(data);
        ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(stop->ref);
        if (!object)
            return 0;
        V3 point = { 0.0f, 0.0f, 0.0f };
        object->GetRootPoint(point);
        GetLocalPoint(point);
        if (!CheckPointInsideVehicle(point))
        {
            path->TempStop(stop->deceleration);
            tempStopTime = stop->duration;
            if (tempStopTime == -1.0f)
                tempStopTime = 1.0e38f;
        }
        return 0;
    }
    else if (command == msgVehicleContinue)
    {
        tempStopTime = 0.0f;
        path->Continue();
    }
    else if (command == msgProjectileHit)
    {
        ProcessProjectileHit(static_cast<SHitInfo*>(data));
        return 0;
    }
    else if (command == msgOpenVehicleDoor)
        PlayDoorSounds(static_cast<const char*>(data), true);
    else if (command == msgCloseVehicleDoor)
        PlayDoorSounds(static_cast<const char*>(data), false);
    else if (command == msgOpenDoorStartFrame)
        openDoorStartFrame = reinterpret_cast<int>(data);
    else if (command == msgCloseDoorEndFrame)
        closeDoorEndFrame = reinterpret_cast<int>(data);
    return ZMoveOnSpline::ClassCommand(command, data);
}

void ZVehicle::SplineUpdate()
{
    HandleTurn();
    UpdateObjectsInFront();
}

void ZVehicle::DriveFwdToSplineVal(float value, bool stop)
{
    MoveToSplineVal(value, stop);
}

void ZVehicle::DriveBkwToSplineVal(float value, bool stop)
{
    MoveToSplineVal(value, stop);
}

void ZVehicle::HandleTurn()
{
    if (path->IsBraking())
        return;
    if (path->IsApproachingTurn())
        path->SetTargetSpeed(moveParam, path->GetStopAccel());
    else if (path->IsLeavingTurn())
        path->SetTargetSpeed(path->GetCruiseSpeed(), path->GetStartAccel());
}
void ZVehicle::UpdateObjectsInFront()
{
    if (tempStopTime > 0.0f)
        tempStopTime -= g_pSysInterface->m_frameDelta;
    else if (tempStopTime < 0.0f)
    {
        tempStopTime = 0.0f;
        path->Continue();
    }

    if (useWarnSystem && (trackRef || refAdditional))
    {
        CreateWarnSystem();
        CreateFrontOfVehicleSystem();
        CalcVehicleFront();
        minDistToObjectInFront = 1.0e38f;
        ZLIST* list = static_cast<ZLIST*>(g_pSysInterface->m_engine->GeomRefToPtr(trackRef));
        if (list)
        {
            REFTAB* table = list->m_refs;
            firstObject = CheckListInFront(table, firstObject, 10);
        }
        ZLIST* additional = static_cast<ZLIST*>(
            g_pSysInterface->m_engine->GeomRefToPtr(refAdditional));
        if (additional)
        {
            REFTAB* table = additional->m_refs;
            firstAdditional = CheckListInFront(table, firstAdditional, 2);
        }
    }
}

int ZVehicle::CheckListInFront(REFTAB* list, int first, int limit)
{
    RefRun it;
    if (list->Count() <= limit)
    {
        list->RunInitNxtRef(&it);
        for (unsigned int ref = list->RunNxtRef(&it); it._RunPtr; ref = list->RunNxtRef(&it))
            CheckObjectInFront(ref);
        return 0;
    }
    unsigned int index = 0;
    int checked = 0;
    list->RunInitNxtRef(&it);
    for (unsigned int ref = list->RunNxtRef(&it); it._RunPtr; ref = list->RunNxtRef(&it))
    {
        if (++index >= first && CheckObjectInFront(ref) && ++checked == limit)
            break;
    }
    if (checked != limit)
    {
        RefRun wrap;
        index = 0;
        list->RunInitNxtRef(&wrap);
        for (ref = list->RunNxtRef(&wrap); wrap._RunPtr; ref = list->RunNxtRef(&wrap))
        {
            ++index;
            if (CheckObjectInFront(ref) && ++checked == limit)
                break;
        }
    }
    return index;
}

bool ZVehicle::CheckObjectInFront(unsigned int ref)
{
    ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (!object || !object->m_pBaseGeom->Active() || object == this)
        return false;
    if (object->IsDerivedFrom(ZLNKWHANDS::TypeID) &&
        static_cast<ZLNKWHANDS*>(object)->IsDead())
        return false;
    V3 point = { 0.0f, 0.0f, 0.0f };
    object->GetRootPoint(point);
    float distance = vdist(point, vehicleFront);
    if (distance < minDistToObjectInFront)
        minDistToObjectInFront = distance;
    if (distance > 5000.0f)
        return true;
    CheckPositionInFront(object, point, distance);
    if (object->IsDerivedFrom(ZVehicle::TypeID))
    {
        ZVehicle* vehicle = static_cast<ZVehicle*>(object);
        CheckPositionInFront(object, vehicle->vehicleFront, distance);
        CheckPositionInFront(object, vehicle->vehicleBack, distance);
    }
    return true;
}

bool ZVehicle::CheckPositionInFront(ZGEOM* object, V3& point, float distance)
{
    bool warned = CheckWarnObject(object, point);
    bool lastCall = CheckObjectLastCallFront(object, point, distance) ||
                    CheckObjectLastCallSides(object, point);
    if (lastCall)
        warned = warned || CheckObjectVehicleHit(object);
    return warned;
}

float ZVehicle::GetMinDistToObjectInFront()
{
    return minDistToObjectInFront;
}

template<class Args>
struct VehicleScriptEvent
{
    const char* event;
    Args args;
};

void ZVehicle::SendVehicleNear(ZGEOM* object, V3& a, V3& b)
{
    VehicleScriptEvent<VehicleNearArgs> message;
    message.event = "VehicleNear";
    vcpy(message.args.vectors[0], a);
    vcpy(message.args.vectors[1], b);
    message.args.ref = g_pSysInterface->m_engine->GeomPtrToRef(this);
    SendCommand(object, msgScriptEvent, &message);
}

void ZVehicle::SendVehicleLastCall(ZGEOM* object, float distance)
{
    VehicleScriptEvent<VehicleLastCallArgs> message;
    message.event = "VehicleLastCall";
    message.args.distance = distance;
    message.args.unknown = 0;
    message.args.ref = g_pSysInterface->m_engine->GeomPtrToRef(this);
    SendCommand(object, msgScriptEvent, &message);
}

void ZVehicle::SendVehicleHit(ZGEOM* object)
{
    VehicleScriptEvent<VehicleHitArgs> message;
    message.event = "VehicleHit";
    vcpy(message.args.vectors[0], vehicleFront);
    vcpy(message.args.vectors[1], path->GetDirection());
    message.args.speed = path->GetSpeed();
    message.args.ref = g_pSysInterface->m_engine->GeomPtrToRef(this);
    SendCommand(object, msgScriptEvent, &message);
}

static inline void VehicleWarningPoints(V3& a, V3& b, const V3& local, const V3& sizeModified)
{
    vset(a, 2.0f * sizeModified[0], local[1], local[2]);
    vset(b, -2.0f * sizeModified[0], local[1], local[2]);
}

bool ZVehicle::CheckWarnObject(ZGEOM* object, V3& point)
{
    V3 local;
    vcpy(local, point);
    ConvertFromGlobalToWarnSystem(local);
    if (CheckPointInsideSizeModified(local) && nearFilter.IsExpired(object))
    {
        V3 a, b;
        VehicleWarningPoints(a, b, local, sizeModified);
        ConvertFromWarnSystemToGlobal(a);
        ConvertFromWarnSystemToGlobal(b);
        SendVehicleNear(object, a, b);
        return true;
    }
    return false;
}

bool ZVehicle::CheckObjectLastCallFront(ZGEOM* object, V3& point, float distance)
{
    V3 local;
    vcpy(local, point);
    ConvertFromGlobalToFrontOfVehicleSystem(local);
    if (CheckPointInsideSizeModified(local) && lastCallFilter.IsExpired(object))
    {
        SendVehicleLastCall(object, distance);
        V3 a, b;
        VehicleWarningPoints(a, b, local, sizeModified);
        ConvertFromFrontOfVehicleSystemToGlobal(a);
        ConvertFromFrontOfVehicleSystemToGlobal(b);
        SendVehicleNear(object, a, b);
        return true;
    }
    return false;
}

bool ZVehicle::CheckObjectLastCallSides(ZGEOM* object, V3& point)
{
    V3 local;
    vcpy(local, point);
    GetLocalPoint(local);
    if (fast_fabs(local[0]) < sizeModified[0] && sizeModified[1] > fast_fabs(local[1]) &&
        size[2] > fast_fabs(local[2]) && lastCallFilter.IsExpired(object))
    {
        SendVehicleLastCall(object, 300.0f);
        V3 a, b;
        VehicleWarningPoints(a, b, local, sizeModified);
        GetRootPoint(a);
        GetRootPoint(b);
        SendVehicleNear(object, a, b);
        return true;
    }
    return false;
}

bool ZVehicle::CheckObjectVehicleHit(ZGEOM* object)
{
    V3 point = { 0.0f, 0.0f, 0.0f };
    object->GetRootPoint(point);
    GetLocalPoint(point);
    if (CheckPointInsideVehicle(point) && hitFilter.IsExpired(object))
    {
        SendVehicleHit(object);
        return true;
    }
    return false;
}

void ZVehicle::CalcVehicleFront()
{
    OriginInRoot(vehicleFront, this);
    V3 direction;
    vcpy(direction, path->GetDirection());
    vsetlen(direction, size[2]);
    vcpy(vehicleBack, vehicleFront);
    vadd(vehicleFront, direction);
    vsub(vehicleBack, direction);
}

void ZVehicle::UseWarnSystem(bool enable)
{
    useWarnSystem = enable;
}

void ZVehicle::CreateWarnSystem()
{
    float distance = path->GetSpeed() * warnTime;
    if (distance < sizeModified[2])
        distance = sizeModified[2];
    else if (distance > 5000.0f)
        distance = 5000.0f;
    float offset = distance / path->PathLength() * path->DirFactor();
    V3 dir;
    path->GetPosDir(warnPos, dir, path->GetSplineVal() + offset);
    createmat(warnMat, dir, 0);
}

void ZVehicle::CreateFrontOfVehicleSystem()
{
    float offset = 200.0f / path->PathLength() * path->DirFactor();
    V3 dir;
    path->GetPosDir(frontPos, dir, path->GetSplineVal() + offset);
    createmat(frontMat, dir, 0);
}

void ZVehicle::ConvertFromWarnSystemToGlobal(V3& point)
{
    vmmul(point, warnMat);
    vadd(point, warnPos);
}

void ZVehicle::ConvertFromGlobalToWarnSystem(V3& point)
{
    vsub(point, warnPos);
    vmtmul(point, warnMat);
}

void ZVehicle::ConvertFromFrontOfVehicleSystemToGlobal(V3& point)
{
    vmmul(point, frontMat);
    vadd(point, frontPos);
}

void ZVehicle::ConvertFromGlobalToFrontOfVehicleSystem(V3& point)
{
    vsub(point, frontPos);
    vmtmul(point, frontMat);
}

bool ZVehicle::CheckPointInsideSizeModified(V3& point)
{
    if (fast_fabs(point[0]) > sizeModified[0] || sizeModified[1] < fast_fabs(point[1]) ||
        sizeModified[2] < fast_fabs(point[2]))
        return false;
    return true;
}

bool ZVehicle::CheckPointInsideVehicle(V3& point)
{
    // The vehicle box keeps the expanded Y extent on both targets.
    if (fast_fabs(point[0]) > size[0] || sizeModified[1] < fast_fabs(point[1]) ||
        size[2] < fast_fabs(point[2]))
        return false;
    return true;
}

void ZVehicle::ProcessProjectileHit(SHitInfo* info)
{
    g_pSysInterface->m_engine->GeomRefToPtr(info->item);
    ZItemTemplateWeapon* weapon = static_cast<ZItemTemplateWeapon*>(
        g_pSysInterface->m_engine->GeomRefToPtr(info->weapon));
    if (weapon && weapon->GetWeaponType() == ZItemTemplateWeapon::RocketLauncher)
        SendCommand(this, msgRocketHit, 0);
}
