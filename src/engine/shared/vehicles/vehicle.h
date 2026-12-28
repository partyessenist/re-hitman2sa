#ifndef REH2_VEHICLE_H
#define REH2_VEHICLE_H

#include "engine/shared/vehicles/moveonspline.h"
#include "engine/shared/vehicles/messagefilter.h"
#include "engine/zstdlib/zmath_types.h"

struct SHitInfo;

#pragma pack(push, 1)
class ZVehicle : public ZMoveOnSpline
{
public:
    enum { TypeID = 0x100bbe };
    ZVehicle(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void Load2();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CopyDataBlock(DBLK*);
    virtual void SplineUpdate();
    virtual void DriveFwdToSplineVal(float, bool);
    virtual void DriveBkwToSplineVal(float, bool);
    virtual void ProcessProjectileHit(SHitInfo*);

    void PlayDoorSounds(const char* name, bool opening);
    void HandleTurn();
    void UpdateObjectsInFront();
    int CheckListInFront(REFTAB* list, int first, int limit);
    bool CheckObjectInFront(unsigned int ref);
    bool CheckPositionInFront(ZGEOM* object, V3& point, float distance);
    float GetMinDistToObjectInFront();
    void SendVehicleNear(ZGEOM* object, V3& a, V3& b);
    void SendVehicleLastCall(ZGEOM* object, float distance);
    void SendVehicleHit(ZGEOM* object);
    bool CheckWarnObject(ZGEOM* object, V3& point);
    bool CheckObjectLastCallFront(ZGEOM* object, V3& point, float distance);
    bool CheckObjectLastCallSides(ZGEOM* object, V3& point);
    bool CheckObjectVehicleHit(ZGEOM* object);
    void CalcVehicleFront();
    void UseWarnSystem(bool enable);

    void CreateWarnSystem();
    void CreateFrontOfVehicleSystem();
    void ConvertFromWarnSystemToGlobal(V3& point);
    void ConvertFromGlobalToWarnSystem(V3& point);
    void ConvertFromFrontOfVehicleSystemToGlobal(V3& point);
    void ConvertFromGlobalToFrontOfVehicleSystem(V3& point);
    bool CheckPointInsideSizeModified(V3& point);
    bool CheckPointInsideVehicle(V3& point);

    // Field names are provisional. Three message filters begin at +0x2ee.
    int turnDirMode;
    bool useWarnSystem;
    V3 size;
    V3 sizeModified;
    float tempStopTime;
    M33 warnMat;
    V3 warnPos;
    float warnTime;
    M33 frontMat;
    V3 frontPos;
    V3 vehicleFront;
    V3 vehicleBack;
    int firstObject;
    int firstAdditional;
    unsigned short msgRocketHit;
    unsigned short msgVehicleTempStop;
    unsigned short msgScriptEvent;
    unsigned short msgVehicleContinue;
    unsigned short msgMoveModify;
    unsigned short msgOpenVehicleDoor;
    unsigned short msgCloseVehicleDoor;
    unsigned short msgOpenDoorStartFrame;
    unsigned short msgCloseDoorEndFrame;
    REF refAdditional;
    int soundOpen;
    int soundClose;
    int openDoorStartFrame;
    int closeDoorEndFrame;
    unsigned char unknown_26e[0x2ee - 0x26e];
    MessageFilter nearFilter;
    MessageFilter lastCallFilter;
    MessageFilter hitFilter;
    float minDistToObjectInFront;
};
#pragma pack(pop)

#endif
