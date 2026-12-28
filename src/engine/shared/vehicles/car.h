#ifndef REH2_CAR_H
#define REH2_CAR_H

#include "engine/shared/vehicles/vehicle.h"
#include "engine/shared/vehicles/undercarriagecar.h"

#pragma pack(push, 1)
class ZCar : public ZVehicle
{
public:
    enum { TypeID = 0x100bbf };
    ZCar(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void CopyDataBlock(DBLK*);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void OnCameraEnter();
    virtual void SplineUpdate();
    virtual void DriveFwdToSplineVal(float, bool);
    virtual void DriveBkwToSplineVal(float, bool);
    virtual void InitCarPosDir(bool);
    virtual int SoundEngineStart();
    virtual int SoundEngineStop();
    virtual int SoundSpeedUp();
    virtual int SoundAirBreak();
    virtual int SoundGearShift();
    virtual void SetSoundParams();
    virtual void SetSkidPitch(int);
    virtual void SetSoundScramble(float, float, int);
    virtual void DriveToSplineVal(float, bool);

    void SetCarSplineVal(float, float);
    void PositionCarDrivingForward(float* point, float (&position)[3], float (&direction)[3], float& angle);
    void PositionCarDrivingBackward(float* point, float (&position)[3], float (&direction)[3], float& angle);
    void CheckPlayerCollision(const float* fromDir, const float* fromPos, float* toDir, float* toPos);
    void UpdateCarPos();
    void UpdateSpecialStates();
    void PlayAccelerationSounds(const char* wave, int speedLine, int airLine, int delayLine);
    void UpdateSound();
    int PlayCarSound(const char* wave);

    // Field names and names of inlined helpers are provisional.
    CUnderCarriageCar undercarriage;
    float carPos[3];
    float carDir[3];
    float switchOffset[3];
    float switchAngle;
    float switchWeight;
    float steeringAngle;
    bool forceDynamics;
    CWheel::RevolveState wheelState;
    float turnIntensity;
    bool compressed;
    ECarType carType;
    float carLength;
    SREF airSound;
    SREF speedUpSound;
    unsigned int runningWave;
    SREF turnSound;
    SREF spinningSound;
    SREF skidSound;
    SREF brakeSound;
    unsigned int scrambleWave;
    int skidPitch;
    int activeSounds;
    float scrambleVolume;
    float scrambleDistance;
    int scrambleCount;
    bool accelArmed;
    TIMETYPE hornTime;
    unsigned short msgSoundStopped;
    ZGEOM* player;
    int drivingBackward;
};
#pragma pack(pop)

#endif
