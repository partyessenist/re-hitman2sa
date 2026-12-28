#ifndef REH2_MOVEONSPLINE_IF_H
#define REH2_MOVEONSPLINE_IF_H

#include "engine/ScriptInterfaces/zgeom_if.h"
#include "engine/shared/vehicles/moveonspline.h"

class ZMoveOnSplineIf : public ZGeomIf
{
public:
    typedef void (ZMoveOnSplineIf::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZMoveOnSplineIf(ZMoveOnSpline*);
    ZMoveOnSplineIf(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZMoveOnSplineIf();
    static OpaqueType_t* __fastcall produce(int);
    static void clean();
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual const char* getTypeName() { return "MoveOnSpline_if"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void ramNuked();
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void SetMoveParams(OpaqueCallParameters_t&);
    void InitSplineVal(OpaqueCallParameters_t&);
    void FindSplineVal(OpaqueCallParameters_t&);
    void MoveToRef(OpaqueCallParameters_t&);
    void GetSplineVal(OpaqueCallParameters_t&);
    void GetRefToPath(OpaqueCallParameters_t&);
    void OffsetSplineVal(OpaqueCallParameters_t&);
    void Stop(OpaqueCallParameters_t&);
    void MoveToSplineVal(OpaqueCallParameters_t&);
    void SetPath(OpaqueCallParameters_t&);
    void SetNextPath(OpaqueCallParameters_t&);
    void Hide(OpaqueCallParameters_t&);
    void PathLen(OpaqueCallParameters_t&);
    void DieRemove(OpaqueCallParameters_t&);
    void Resurrect(OpaqueCallParameters_t&);
    void GetExitRef(OpaqueCallParameters_t&);
    void GetDeploymentRef(OpaqueCallParameters_t&);
    void GetCurrentSoundSet(OpaqueCallParameters_t&);
    void SetMoveSoundParams(OpaqueCallParameters_t&);
    void SetRollingSoundParams(OpaqueCallParameters_t&);
    void StartMoveSound(OpaqueCallParameters_t&);
    void StartRollingSound(OpaqueCallParameters_t&);
    void StopMoveSound(OpaqueCallParameters_t&);
    void StopRollingSound(OpaqueCallParameters_t&);
    void PlayAnimSegment(OpaqueCallParameters_t&);

    ZMoveOnSpline* movement;
};

#endif
