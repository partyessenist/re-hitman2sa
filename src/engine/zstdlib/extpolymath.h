#ifndef REH2_EXTPOLYMATH_H
#define REH2_EXTPOLYMATH_H

#include "engine/ref.h"
#include "tempstripsuniqueid.h"
#include "zmath_types.h"
#include <stddef.h>

#pragma pack(push, 1)
struct COLI
{
    COLI();
    void Normal(float* normal) const;

    V3 lp, ln, curcp;
    V1 curt;
    V3 cp;
    V1 t;
    unsigned int m_BoneId;
    STempStripsUniqueId m_HitCache;
    REF ColiRef;
    V3 vP1, vP2, vP3;
    bool m_bBothSides;
};

#pragma pack(pop)

bool __fastcall LineVS_AABB(float fMinX, float fMinY, float fMinZ,
    float fMaxX, float fMaxY, float fMaxZ,
    float fLinePosX, float fLinePosY, float fLinePosZ,
    float fLineVecX, float fLineVecY, float fLineVecZ, float* pT);

void __fastcall TransformBox(const float* Mat, float* Size);

V1 __fastcall CalcPlaneCut(const float* pn, const float* pp, const float* lp,
    const float* lv, float* cp, bool TwoSided);

bool __fastcall IntersectTriangleAndLine(const float* orig, const float* dir,
    const float* vert0, const float* vert1, const float* vert2, float& t, bool bBothSides);

V1 __fastcall DistanceBoxAndPoint(const float* p0, const float* s0);

V1 __fastcall DistanceTriangleAndPoint(const float* lp, const float* pn,
    const float* rv0, const float* rv1, const float* rv2);

int __fastcall DVFitElip(float* v1, float minasizx, float minasizy,
    float maxasizx, float maxasizy, float* stat);

int __fastcall ClipFace(float* dst, const float* pos, const float* norm,
    const float* src, int nrcds);

float __fastcall ClipLinePlane(float* v, const float* planepos, const float* planenorm,
    const float* linepos, const float* linevect);

int __fastcall MakeInclusivePolygon(float* dst, const float* src1, int nrcds1,
    const float* src2, int nrcds2, const float* planenorm);

float __fastcall PolyArea(const float* pVerts, int nrVerts);

int* __fastcall PointBoxOutline(const float* Point, const float* BC, const float* M0);

#endif
