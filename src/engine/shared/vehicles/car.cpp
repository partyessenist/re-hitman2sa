#define REH2_SOURCE_FILE "Z:\\code\\engine\\shared\\vehicles\\car.cpp"

#include "engine/shared/vehicles/car.h"
#include "engine/shared/moveutils/movealongpath.h"
#include "engine/audio/soundset_inline.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/geomsextend/movemodify.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/shared/vehicles/vehicleangles.h"

__declspec(dllexport) ZGEOMCLASSINFO ZCar_ClassInfo("ZCar", sizeof(ZCar), "ZVehicle", ZCar::TypeID, 0, 0,
    ZGEOMAllocator<ZCar>::AllocOne);

ZCar::ZCar(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZVehicle(info, name, base)
{
    forceDynamics = false;
    wheelState = CWheel::Rolling;
    turnIntensity = 0.0f;
    carType = LightCar;
    carLength = 120.0f;
    player = 0;
    airSound = 0;
    speedUpSound = 0;
    runningWave = 0;
    turnSound = 0;
    spinningSound = 0;
    skidSound = 0;
    brakeSound = 0;
    scrambleVolume = 0.0f;
    scrambleDistance = 1.0f;
    scrambleCount = 3;
    accelArmed = true;
    float* offset = switchOffset;
    offset[0] = offset[1] = offset[2] = 0.0f;
    switchAngle = 0.0f;
    switchWeight = 0.0f;
    steeringAngle = 0.0f;
    skidPitch = 0;
    activeSounds = 0;
    msgSoundStopped = REH2_REGISTER_MESSAGE("MSG_SOUNDNOTIFYSTOPPED", 43);
    hornTime = TIMETYPE(0);
}

bool ZCar::Save(ZSaveGame* game)
{
    if (!ZVehicle::Save(game))
        return false;
    undercarriage.Save(game);
    *game << splinePos;
    *game << splineMat;
    *game << carPos;
    *game << carDir;
    *game << switchOffset;
    *game << switchAngle;
    *game << switchWeight;
    *game << steeringAngle;
    game->Add(&wheelState, sizeof(wheelState));
    *game << turnIntensity;
    *game << compressed;
    game->Add(&carType, sizeof(carType));
    *game << carLength;
    *game << airSound;
    *game << speedUpSound;
    *game << runningWave;
    *game << turnSound;
    *game << spinningSound;
    *game << skidSound;
    *game << brakeSound;
    *game << scrambleWave;
    *game << skidPitch;
    *game << scrambleVolume;
    *game << scrambleDistance;
    *game << scrambleCount;
    *game << activeSounds;
    *game << hornTime;
    *game << forceDynamics;
    return true;
}

bool ZCar::Load(ZLoadGame* game)
{
    if (!ZVehicle::Load(game))
        return false;
    undercarriage.Load(game);
    *game >> splinePos;
    *game >> splineMat;
    *game >> carPos;
    *game >> carDir;
    *game >> switchOffset;
    *game >> switchAngle;
    *game >> switchWeight;
    *game >> steeringAngle;
    game->Get(&wheelState, sizeof(wheelState));
    *game >> turnIntensity;
    *game >> compressed;
    game->Get(&carType, sizeof(carType));
    *game >> carLength;
    *game >> airSound;
    *game >> speedUpSound;
    *game >> runningWave;
    *game >> turnSound;
    *game >> spinningSound;
    *game >> skidSound;
    *game >> brakeSound;
    *game >> scrambleWave;
    *game >> skidPitch;
    *game >> scrambleVolume;
    *game >> scrambleDistance;
    *game >> scrambleCount;
    *game >> activeSounds;
    *game >> hornTime;
    *game >> forceDynamics;
    unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround");
    player = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    return true;
}

void ZCar::Load2()
{
    ZVehicle::Load2();
}

void ZCar::CopyDataBlock(DBLK* block)
{
    ZVehicle::CopyDataBlock(block);
    block->Get(reinterpret_cast<int*>(&carType), 1);
    block->Get(&carLength, 1);
    block->NextBlock();
}

void ZCar::ClassInit()
{
    ZVehicle::ClassInit();
    undercarriage.Init(this, carType, carLength);
    if (g_pSysInterface->m_sound)
        runningWave = FindSoundSetMember(soundSet, "*Running*");
    GetRootTM(splineMat, splinePos);
}

void ZCar::ClassInit2()
{
    ZVehicle::ClassInit2();
    unsigned int ref = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround");
    player = g_pSysInterface->m_engine->GeomRefToPtr(ref);
}

int ZCar::ClassCommand(unsigned short command, void* data)
{
    if (command == msgSoundStopped && activeSounds > 0)
        --activeSounds;
    return ZVehicle::ClassCommand(command, data);
}

void ZCar::OnCameraEnter()
{
    bool forward = true;
    if (drivingBackward == 1)
        forward = false;
    InitCarPosDir(forward);
}

void ZCar::InitCarPosDir(bool forward)
{
    float position[3], direction[3], offset[3];
    vcpy(position, path->GetPosition());
    position[1] += 100.0f;
    vcpy(direction, path->GetDirection());
    direction[1] = 0.0f;
    vnorm(direction);
    if (forward)
    {
        vaddscalar(offset, position, direction, -undercarriage.GetFrontOffset());
        drivingBackward = 0;
    }
    else
    {
        vneg(direction);
        vaddscalar(offset, position, direction, undercarriage.GetRearOffset());
        drivingBackward = 1;
    }
    undercarriage.InitPosDir(offset, direction);
    vcpy(carDir, direction);
    vcpy(carPos, position);
    undercarriage.GetMatPos(splineMat, splinePos);
}

// The earlier Windows entry accepts two floats but only forwards the first.
inline void ZCar::SetCarSplineVal(float initial, float)
{
    path->InitSplineVal(initial);
}

void ZCar::SplineUpdate()
{
    ZVehicle::SplineUpdate();
    UpdateCarPos();
    UpdateSound();
    UpdateSpecialStates();
}

void ZCar::DriveFwdToSplineVal(float value, bool stop)
{
    ZVehicle::DriveFwdToSplineVal(value, stop);
    if (drivingBackward == 1)
    {
        float front[3], position[3];
        vaddscalar(front, m_pBaseGeom->Pos(), carDir, undercarriage.GetFrontOffset());
        path->AddDistance((undercarriage.GetRearOffset() + undercarriage.GetFrontOffset()) *
                          path->DirFactor());
        vcpy(position, path->GetPosition());
        vsub(switchOffset, front, position);
        switchOffset[1] = 0.0f;
        switchAngle = 0.0f;
        switchWeight = 1.0f;
        drivingBackward = 0;
    }
}

void ZCar::DriveBkwToSplineVal(float value, bool stop)
{
    ZVehicle::DriveBkwToSplineVal(value, stop);
    if (drivingBackward == 0)
    {
        float back[3], position[3], direction[3], cross[3];
        vaddscalar(back, m_pBaseGeom->Pos(), carDir, -undercarriage.GetRearOffset());
        path->AddDistance((undercarriage.GetRearOffset() + undercarriage.GetFrontOffset()) *
                          path->DirFactor());
        vcpy(position, path->GetPosition());
        vsub(switchOffset, back, position);
        switchOffset[1] = 0.0f;
        vcpy(direction, path->GetDirection());
        direction[1] = 0.0f;
        vscalar(direction, -1.0f);
        vnorm(direction);
        switchAngle = vangle(direction, carDir);
        vcross(cross, direction, carDir);
        if (cross[1] < 0.0f)
            switchAngle = -switchAngle;
        switchWeight = 1.0f;
        drivingBackward = 1;
    }
}

void ZCar::DriveToSplineVal(float value, bool stop)
{
    float sign = value - path->GetSplineVal() > 0.0f ? 1.0f : -1.0f;
    float direction[3];
    vcpy(direction, path->GetDirection());
    if (!(sign * path->DirFactor() > 0.0f))
        vneg(direction);
    if (vdot(direction, carDir) > 0.0f)
        DriveFwdToSplineVal(value, stop);
    else
        DriveBkwToSplineVal(value, stop);
}

void ZCar::PositionCarDrivingForward(float* point, float (&position)[3], float (&direction)[3], float& angle)
{
    float rear[3], tangent[3], cross[3];
    vaddscalar(rear, m_pBaseGeom->Pos(), carDir, -undercarriage.GetRearOffset());
    vsub(direction, point, rear);
    direction[1] = 0.0f;
    vnorm(direction);
    vaddscalar(position, point, direction, -undercarriage.GetFrontOffset());
    vcpy(tangent, path->GetDirection());
    tangent[1] = 0.0f;
    angle = vangle(tangent, direction);
    vcross(cross, tangent, direction);
    if (cross[1] > 0.0f)
        angle = -angle;
}

void ZCar::PositionCarDrivingBackward(float* point, float (&position)[3], float (&direction)[3], float& angle)
{
    vcpy(direction, path->GetDirection());
    direction[1] = 0.0f;
    vscalar(direction, -1.0f);
    vnorm(direction);
    if (switchWeight > 0.0f)
    {
        float rot[3] = { 0.0f, switchAngle * switchWeight, 0.0f };
        vrot(direction, rot);
    }
    vaddscalar(position, point, direction, undercarriage.GetRearOffset());
    float change[3];
    vsub(change, carDir, direction);
    vscalar(change, undercarriage.GetFrontOffset() + undercarriage.GetRearOffset());
    vadd(change, carPos);
    vsub(change, point);
    if (vlen(change) > 0.1f)
    {
        float cross[3];
        angle = vangle(direction, change);
        vcross(cross, direction, change);
        if (cross[1] > 0.0f)
            angle = -angle;
    }
}

void ZCar::CheckPlayerCollision(const float* fromDir, const float* fromPos, float* toDir, float* toPos)
{
    float point[3] = { 0.0f, 0.0f, 0.0f };
    player->GetRootPoint(point);
    GetLocalPoint(point);
    float radius = m_pBaseGeom->GetRadius();
    if (vdist(point, m_pBaseGeom->Cen()) < radius + 200.0f)
    {
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(bodyRef);
        float matrix[9], pos[3], extent[3];
        geom->GetRootTM(matrix, pos);
        GetLocalMatPos(matrix, pos);
        vcpy(extent, geom->Size());
        TransformBox(matrix, extent);

        SPlayerMoveModify move;
        move.modified = false;
        move.result = 1.0f;
        move.geom = geom;
        move.amount = 100.0f;
        vcpy(move.size, extent);
        move.size[1] += 50.0f;
        vset(pos, fromDir[0], 0.0f, fromDir[2]);
        createmat(move.fromMatrix, pos, 0);
        vset(pos, toDir[0], 0.0f, toDir[2]);
        createmat(move.toMatrix, pos, 0);
        vcpy(move.fromPosition, fromPos);
        vcpy(move.toPosition, toPos);
        move.modified = false;
        SendCommand(player, msgMoveModify, &move);
    }
}

void ZCar::UpdateCarPos()
{
    float matrix[9], position[3], point[3], center[3], direction[3];
    mcpy(matrix, splineMat);
    vcpy(position, splinePos);
    vcpy(point, path->GetPosition());
    if (switchWeight > 0.0f)
        vaddscalar(point, switchOffset, switchWeight);
    if (path->IsIdle())
        vcpy(center, splinePos);
    else
    {
        if (drivingBackward == 0)
            PositionCarDrivingForward(point, center, direction, steeringAngle);
        else if (drivingBackward == 1)
            PositionCarDrivingBackward(point, center, direction, steeringAngle);
        REH2_LIMIT_VEHICLE_ANGLE(steeringAngle);
        if (switchWeight > 0.0f)
            switchWeight -= 0.01f;
        vcpy(carPos, point);
        vcpy(carDir, direction);
    }

    float sign = drivingBackward == 1 ? -1.0f : 1.0f;
    if (bodyRef)
    {
        ZGEOM* body = g_pSysInterface->m_engine->GeomRefToPtr(bodyRef);
        if (!(body->m_pBaseGeom->Control() & BaseGeomControl::InDrawSet) && !forceDynamics)
        {
            createmat(matrix, carDir, 0);
            vcpy(position, center);
        }
        else
            undercarriage.FrameUpdate(matrix, position, center, carDir, path->GetSpeed(),
                                      path->GetAcceleration(), steeringAngle, sign);
    }
    CheckPlayerCollision(splineMat, splinePos, matrix, position);
    SetRootTM(matrix, position);
    mcpy(splineMat, matrix);
    vcpy(splinePos, position);
}

void ZCar::UpdateSpecialStates()
{
    wheelState = undercarriage.m_wheels[0].GetRevolveState();
    // Threshold of two degrees. Scale the turn by the reciprocal of ten degrees.
    float turn = fast_fabs(path->GetTurnAngle());
    if (turn > 0.034906585f)
        turnIntensity = (turn * 5.72957754f) * (path->GetSpeed() * 0.002f);
    else
        turnIntensity = 0.0f;
    compressed = bool(undercarriage.m_compression);
}

inline void ZCar::PlayAccelerationSounds(const char* wave, int speedLine, int airLine, int delayLine)
{
    if (g_pSysInterface->FRand(REH2_SOURCE_FILE, speedLine) > 0.5f)
    {
        speedUpSound = PlaySound(FindSoundSetMember(soundSet, wave));
        ZSoundObject* sound = REH2_RESOLVE_SOUND(speedUpSound);
        if (sound)
            sound->SetPitch(int(path->GetSpeed() * (moveSoundParam * 0.5f)));
    }
    if (g_pSysInterface->FRand(REH2_SOURCE_FILE, airLine) > 0.5f)
    {
        airSound = PlaySound(FindSoundSetMember(soundSet, "*Air*"));
        ZSoundObject* sound = REH2_RESOLVE_SOUND(airSound);
        if (sound)
            sound->m_delay = (g_pSysInterface->FRand(REH2_SOURCE_FILE, delayLine) * 1000.0f + 500.0f) * 0.001f;
    }
    accelArmed = false;
}

void ZCar::UpdateSound()
{
    if (!g_pSysInterface->m_sound)
        return;

    if (!hornTime.secs)
        hornTime = g_pSysInterface->m_frameTime;
    if (path->IsInTurn())
    {
        if (path->GetTurnAngle() > 10.0f)
            turnSound = PlaySound(FindSoundSetMember(soundSet, "*Turn*"));
        else
            StopAndClearSound(this, &ZCar::turnSound);
    }

    float acceleration = path->GetAcceleration();
    if (acceleration <= 0.0f)
        accelArmed = true;
    if (accelArmed)
    {
        if (acceleration > 200.0f)
            PlayAccelerationSounds("*Engine_SpeedUp*", 608, 617, 623);
        else if (acceleration > 100.0f)
            PlayAccelerationSounds("*Engine_SpeedUp_Low*", 630, 639, 645);
    }

    if (GetMinDistToObjectInFront() < 900.0f && path->GetSpeed() != 0.0f &&
        g_pSysInterface->m_frameTime.secs > (hornTime + TIMETYPE(3)).secs)
    {
        hornTime = TIMETYPE(0);
        if (g_pSysInterface->FRand(REH2_SOURCE_FILE, 657) > 0.85f)
            PlaySound(FindSoundSetMember(soundSet, "*Horn*"));
    }

    if (compressed && scrambleVolume != 0.0f && activeSounds <= scrambleCount)
    {
        scrambleWave = FindSoundSetMember(soundSet, "*Scramble*");
        SREF ref = PlaySound(scrambleWave);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
        {
            float volume = scrambleVolume;
            sound->m_level = volume - g_pSysInterface->FRand(REH2_SOURCE_FILE, 678) * 0.25f;
            sound->SetPitch(int((g_pSysInterface->FRand(REH2_SOURCE_FILE, 679) - 0.75f) * 100.0f));
            sound->SetMinDistance(scrambleDistance);
        }
        ++activeSounds;
    }

    switch (wheelState)
    {
    case CWheel::Locked:
        StopAndClearSound(this, &ZCar::spinningSound);
        if (!skidSound)
            skidSound = PlaySound(FindSoundSetMember(soundSet, "*Skid*"));
        if (skidSound)
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(skidSound);
            if (sound)
            {
                sound->SetPitch(skidPitch);
                sound->SetMinDistance(1.5f);
            }
        }
        if (!brakeSound)
            brakeSound = PlaySound(FindSoundSetMember(soundSet, "*_Break*"));
        break;
    case CWheel::Spinning:
        StopAndClearSound(this, &ZCar::skidSound);
        StopAndClearSound(this, &ZCar::brakeSound);
        if (!spinningSound)
            spinningSound = PlaySound(FindSoundSetMember(soundSet, "*Spinning*"));
        break;
    case CWheel::Rolling:
        StopAndClearSound(this, &ZCar::spinningSound);
        StopAndClearSound(this, &ZCar::skidSound);
        StopAndClearSound(this, &ZCar::brakeSound);
        break;
    }
}

inline int ZCar::PlayCarSound(const char* wave)
{
    if (!g_pSysInterface->m_sound)
        return 0;
    return PlaySound(FindSoundSetMember(soundSet, wave));
}

int ZCar::SoundEngineStart()
{
    return PlayCarSound("*Start*");
}

int ZCar::SoundEngineStop()
{
    return PlayCarSound("*Stop*");
}

int ZCar::SoundSpeedUp()
{
    return PlayCarSound("*Speed*");
}

int ZCar::SoundAirBreak()
{
    return PlayCarSound("*Air*");
}

int ZCar::SoundGearShift()
{
    return PlayCarSound("*Gear*");
}

void ZCar::SetSoundParams()
{
}

void ZCar::SetSkidPitch(int pitch)
{
    skidPitch = pitch;
}

void ZCar::SetSoundScramble(float volume, float scale, int count)
{
    if (volume != 0.0f)
        scrambleVolume = SignedPower(10.0f, volume * 0.05f);
    scrambleDistance = scale;
    scrambleCount = count;
}
