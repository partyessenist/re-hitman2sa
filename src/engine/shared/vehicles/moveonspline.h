#ifndef REH2_MOVEONSPLINE_H
#define REH2_MOVEONSPLINE_H

#include "engine/geomsbase/zgroup.h"
#include "engine/zstdlib/zrunmatposanim.h"
#include "engine/shared/moveutils/movealongpath.h"

// Windows virtual slots after FindMaskGeom follow the ZMoveOnSpline table at 0x65e010.
// Field types follow the stream operators. Names and state labels are provisional.
#pragma pack(push, 1)
class ZMoveOnSpline : public ZGROUP
{
public:
    enum { TypeID = 0x100bbd };
    ZMoveOnSpline(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZMoveOnSpline();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void CopyDataBlock(DBLK*);
    virtual bool DynamicGroupOnScreen();
    virtual int ClassCommand(unsigned short command, void* data);
    virtual void ClassFrameUpdate();
    virtual void Hide(bool);
    virtual void OnCameraEnter();
    virtual void SetPath(unsigned int, float);
    virtual void SetMoveParams(float, float, float, float);
    virtual void InitSplineVal(float);
    virtual float PathLen();
    virtual unsigned int GetRefToPath();
    virtual int PlaySound(int wave);
    virtual void StopSound(int ref);
    virtual void SendSplineDone();
    virtual void MoveToSplineVal(float, bool);
    virtual float FindSplineVal(unsigned int, float);
    virtual float GetSplineVal();
    virtual float OffsetSplineVal(float);
    virtual void GetAimPoint(float* point, ZGEOM* object);
    virtual void GetAimPoint(float* point, unsigned int ref);
    bool TargetValid(unsigned int ref);
    virtual void PlayAnimSegment(const char*, float, float, bool, float);
    virtual void Resurrect(float);
    virtual void DieRemove(unsigned int, int);
    virtual void UpdateCutSeq();
    virtual unsigned int CreateWeapon(unsigned int ref, ZGROUP* parent);
    virtual int StartMoveSound();
    virtual int StartRollingSound();
    virtual void StopMoveSound();
    virtual void StopRollingSound();
    virtual void SetMoveSoundParams(int, float);
    virtual void SetRollingSoundParams(int, float);
    virtual void UpdateMoveSound();
    virtual unsigned int GetCurrentSoundSet();
    virtual void SplineUpdate() {}
    virtual unsigned int GetExitRef();
    virtual unsigned int GetDeploymentRef();

    void RegisterWithVisionSystem();
    void SetNextPath(unsigned int ref, float value);
    void GetMat(float (&matrix)[9], float (&direction)[3], float roll, float tilt);
    void AnimUpdate();
    void UpdateWeaponFireAndPos(unsigned int ref, const float* target,
                                const float* matrix, const float* position, bool fire);

    // Helper names are provisional.
    int StartPathSound(SREF& ref, const unsigned int& wave, float distance);
    void UpdatePathPitch(SREF ref, const int& pitch, const float& factor);

    CMoveAlongPath* path;
    float splinePos[3];
    float splineMat[9];
    unsigned char unknown_90[0xc0 - 0x90];
    unsigned int lastRenderPass;
    float moveParam;
    int mode;
    float preReachDistance;
    bool reachedSent;
    bool preReachedSent;
    REF pathRef;
    REF trackRef;
    REF listRef;
    REF bodyRef;
    REFTAB* exitRefs;
    REFTAB* deploymentRefs;
    unsigned int soundSet;
    ZRunMatPosAnim animation;
    ZGEOM* animGeom;
    V3 animPos;
    M33 animMat;
    int animStart;
    int animEnd;
    float unknown_13f;
    float unknown_143;
    float matrix[9];
    ZGEOM* cutSeq;
    ZGEOM* geom;
    float cutSeqTime;
    unsigned int moveWave;
    SREF moveSoundRef;
    unsigned int rollingWave;
    SREF rollingSoundRef;
    int moveSound;
    float moveSoundParam;
    int rollingSound;
    float rollingSoundParam;
    unsigned short msgReachedDest;
    unsigned short msgPreReachedDest;
    unsigned short msgProjectileHit;
    unsigned short msgObjectVisible;
    unsigned short msgObjectNotVisible;
    unsigned short msgAnimDone;
};
#pragma pack(pop)

#endif
