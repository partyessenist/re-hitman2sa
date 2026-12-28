#ifndef REH2_HM2BASECAMERA_H
#define REH2_HM2BASECAMERA_H

#include "engine/camera/basecamera.h"
#include "engine/zstdlib/extpolymath.h"

class ZHITMAN2;

#pragma pack(push, 1)
class ZHM2CameraCollision
{
public:
    ZHM2CameraCollision();
    void CalcCollisionParameters(ZGEOM* geom, float* start, float* end);
    bool CheckColi(ZGEOM* geom, float* start, float* end);
    void UpdateColiLengthTimed();
    void ResetColiLengthTimed();
    float TimedDistance() const;

    struct Collision
    {
        COLI hit;
        float distance;
        bool active;
    };
    Collision m_hits[5];
    float m_length;
    bool m_collided;
    float m_radius;
    float m_unknown_0243;
    int m_nearest;
    float m_timedLength;
    TIMETYPE m_time;
};

class ZHM2BaseCamera : public ZBaseCamera
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual void Init2();
    virtual void End();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void ActivateCamera(CMAINCAMERACONTROL* control);
    virtual void DeactivateCamera();
    virtual void FrameUpdate();
    virtual bool UpdateCameraPosition(float*, float*, float*) { return false; }
    virtual bool Is1stPerson();
    virtual void InitData();
    virtual void GetFocalOffset(float*);
    virtual void InitActionOffsets();
    virtual void GetFocalPos(float* pos, bool offset);

    void CalcCameraRoomHint1stPerson();
    void CalcCameraRoomHint3rdPerson();
    ZGEOM* FollowGeom();
    REF FollowRef();
    void SetInitialAngles();
    float InitialPitch(float* position);
    void ApplyActionOffset(float* position, float* offset);
    void AdjustCameraLength(float* position, float length);
    bool CheckCameraLength(float* position, float* length);
    void EndStickCamera();
    void SampleCameraOrientation(REF ref);
    void CalculateAnglesFromPosition(float* direction, float* yaw, float* pitch);
    bool ScreenSelectHack(SScreenSelect* result, ZCAMERA* camera);
    float AngPul(float angle, float target, float step);
    float DistPul(float distance, float target, float step);
    float LimAngle(float angle);
    void ReadUserInput(float* movement);
    void SendCameraHeading();
    void SetCamPosDir(const float* pos, const float* direction);
    void SetPosLookPos(float* pos, float* target);
    void AddFocalPos(float* pos, bool offset);
    void GetVectorCameraFocal(float* direction, bool offset);
    void InitializeCameraLengthParamters(float length, float limit);
    float CalculateCameraLength(float yaw, float pitch);
    void UpdateColiDist(float distance);
    float GetShortestColiDist(float distance);
    float GetCameraFollowAngleDiff();
    void CameraCalcRotVector(float* out, float horizontal, float vertical);

    CMAINCAMERACONTROL* m_control;
    unsigned int m_unknown_008a;
    ZHITMAN2* m_hitman;
    float m_anglesA[2];
    float m_anglesB[2];
    float m_positionA[3];
    float m_positionB[3];
    float m_matrixA[9];
    float m_positionC[3];
    float m_matrixB[9];
    float m_focalOffset[3];
    float m_offset[3];
    unsigned short m_heading;
    float m_currentDist;
    float m_preferredDist;
    float m_collisionDist;
    TIMETYPE m_time;
    bool m_unknown_0138;
    float m_length;
    float m_scale;
    float m_value;
    float m_limit;
    float m_vectorA[3];
    float m_vectorB[3];
    ZHM2CameraCollision* m_collision;
    V3 m_offsets[5];
};
#pragma pack(pop)

#endif
