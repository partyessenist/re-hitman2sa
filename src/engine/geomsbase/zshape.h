#ifndef REH2_ZSHAPE_H
#define REH2_ZSHAPE_H

#include "zgeom.h"

template<class T> class Spline;

class ZSHAPE : public ZGEOM
{
public:
    enum { TypeID = 0x4000022 };

    ZSHAPE(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZSHAPE();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CopyData(const ZGEOM*);
    virtual void CopyDataBlock(DBLK*);
    float* GetVertices();
    int* GetIndices();
    virtual void DefineSplines();
    virtual float GetClosestPoint(float, const float*, float);
    virtual float GetEvenLen(float, float);
    virtual float GetShapeLen();
    virtual float* GetSegment(float, float*);
    virtual float GetSegmentTimeFromPos(const float*, const float*);
    virtual float GetTimeFromPos(const float*, const float*);
    virtual float GetDistToSegment(float*, const float*, const float*);
    virtual float GetSegmentStartTime(const float*);
    virtual float GetSegmentEndTime(const float*);
    virtual void GetSplinePos(float*, float);
    virtual void GetSplineVelocity(float*, float);
    // VC6 emits the overloaded pair in reverse declaration order.
    virtual void GetSplinePosVelocity(float*, float*, float);
    virtual float GetSplinePosVelocity(float*, float*, float, float*);
    virtual void GetEvenSplinePos(float*, float);
    virtual void GetEvenSplinePosVelocity(float*, float*, float);
    virtual void CalcCenSize();
    virtual void DebugDraw(float);

private:
    __forceinline void FinishEvenSplinePos(int i, float* pos, float distance,
                                           float total, float len, bool exhausted);
    inline void FinishEvenSplinePos(int i, float* pos, float* velocity,
                                   float distance, float total, float len, bool exhausted);

    // Windows offsets 0x18 and 0x1c. Member names are inferred.
    float length;
    Spline<float>* splines;
};

#endif
