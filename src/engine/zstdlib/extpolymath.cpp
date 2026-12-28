#include "extpolymath.h"
#include "zmath.h"
#include "zmath_types.h"
#include "zmath_inline.h"
#ifdef _DEBUG
#include "engine/system/syscom.h"
#endif

COLI::COLI()
{
    t = 1.0f;
    ColiRef = 0;
    m_bBothSides = true;
}

// The supplementary Windows images and SLUS retain CalcReflection.
// Inline keeps it and the other unused helpers out of the retail links.
inline bool __fastcall CalcReflection(float* s0, const float* n0)
{
    V1 dot = vdot(s0, n0);
    if (dot > 0.00001f)
        return false;
    if (dot > -0.00001f)
        dot = -0.2f;
    V3 n1;
    vscalar(n1, n0, dot);
    vsub(s0, n1);
    return true;
}

bool __fastcall LineVS_AABB(float fMinX, float fMinY, float fMinZ,
    float fMaxX, float fMaxY, float fMaxZ,
    float fLinePosX, float fLinePosY, float fLinePosZ,
    float fLineVecX, float fLineVecY, float fLineVecZ, float* pT)
{
    float fTx = -1.0f, fTy = -1.0f, fTz = -1.0f;
    if (fMinX <= fLinePosX && fLinePosX <= fMaxX &&
        fMinY <= fLinePosY && fLinePosY <= fMaxY &&
        fMinZ <= fLinePosZ && fLinePosZ <= fMaxZ)
    {
        *pT = 0.0f;
        return true;
    }
    if (fLineVecX != 0.0f)
        fTx = ((fLineVecX < 0.0f ? fMaxX : fMinX) - fLinePosX) / fLineVecX;
    if (fLineVecY != 0.0f)
        fTy = ((fLineVecY < 0.0f ? fMaxY : fMinY) - fLinePosY) / fLineVecY;
    if (fLineVecZ != 0.0f)
        fTz = ((fLineVecZ < 0.0f ? fMaxZ : fMinZ) - fLinePosZ) / fLineVecZ;
    float fT;
    if (fTx >= fTy && fTx >= fTz)
    {
        fT = fTx;
        float a = fT * fLineVecY + fLinePosY;
        float b = fT * fLineVecZ + fLinePosZ;
        if (fMinY > a || a > fMaxY || fMinZ > b || b > fMaxZ)
            return false;
    }
    else if (fTy >= fTz)
    {
        fT = fTy;
        float a = fT * fLineVecZ + fLinePosZ;
        float b = fT * fLineVecX + fLinePosX;
        if (fMinZ > a || a > fMaxZ || fMinX > b || b > fMaxX)
            return false;
    }
    else
    {
        fT = fTz;
        float a = fT * fLineVecX + fLinePosX;
        float b = fT * fLineVecY + fLinePosY;
        if (fMinX > a || a > fMaxX || fMinY > b || b > fMaxY)
            return false;
    }
    *pT = fT;
    return fT >= 0.0f && fT <= 1.0f;
}

// The earlier Windows images project 24-byte records. The name and
// parameter types are inferred. The first call supplies the stride.
#if defined(_MSC_VER) && defined(_M_IX86) && !defined(REH2_VECTOR_SCALAR)
inline void __fastcall ProjectVertices(float* dst, const float* matrix,
    const float* translation, const float* src, const float* projection, int count, int stride)
{
    static int step = stride;
    __asm
    {
        pushad
        mov eax, dst
        mov edx, matrix
        mov ebx, translation
        mov ecx, src
        mov esi, projection
        mov edi, count
        mov ebp, [esi+8]
    projectNext:
        fld dword ptr [esi+4]
        fld dword ptr [esi]
        fld dword ptr [ecx]
        fadd dword ptr [ebx]
        fld dword ptr [ecx+4]
        mov dword ptr [eax+8], 0
        fadd dword ptr [ebx+4]
        fld dword ptr [ecx+8]
        fadd dword ptr [ebx+8]
        fstp dword ptr [eax+20]
        fstp dword ptr [eax+16]
        fst dword ptr [eax+12]
    }
    REH2_TRANSFORM_PRODUCTS(eax+12, edx, 24, 28, 32, 12, 16, 20, 0, 4, 8)
    __asm
    {
        fstp dword ptr [eax+12]
        fstp dword ptr [eax+16]
        fst dword ptr [eax+20]
        cmp ebp, [eax+20]
        jle useDepth
        fstp dword ptr [eax]
        fld dword ptr [esi+8]
    useDepth:
        fdivp st(1), st
        fld dword ptr [eax+12]
        fmul st, st(1)
        fxch st(1)
        fmul dword ptr [eax+16]
        fmulp st(2), st
        add ecx, step
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        add eax, 24
        dec edi
        jnz projectNext
        popad
    }
}
#endif

void __fastcall TransformBox(const float* Mat, float* Size)
{
    V3 NewSize;
    NewSize[0] = static_cast<float>(fabs(Mat[6] * Size[0]))
               + static_cast<float>(fabs(Mat[3] * Size[1]))
               + static_cast<float>(fabs(Mat[0] * Size[2]));
    NewSize[1] = static_cast<float>(fabs(Mat[7] * Size[0]))
               + static_cast<float>(fabs(Mat[4] * Size[1]))
               + static_cast<float>(fabs(Mat[1] * Size[2]));
    NewSize[2] = static_cast<float>(fabs(Mat[8] * Size[0]))
               + static_cast<float>(fabs(Mat[5] * Size[1]))
               + static_cast<float>(fabs(Mat[2] * Size[2]));
    vcpy(Size, NewSize);
}

V1 __fastcall PointLineDist(const float* lp, const float* ld, const float* pp)
{
    V3 v0, v1;
    vsub(v0, lp, pp);
    vcross(v1, ld, v0);
    return vlen(v1);
}

float __fastcall LineLineDist(const float* ls1, const float* le1,
    const float* ls2, const float* le2)
{
    V3 H1minusH2, e1, e2;
    vsub(H1minusH2, ls1, ls2);
    vsub(e1, le1, ls1);
    vsub(e2, le2, ls2);

    const float a = vdot(e1, e1);
    const float b = vdot(e2, e2);
    const float c = vdot(e1, e2);
    const float d = vdot(e1, H1minusH2);
    const float e = vdot(e2, H1minusH2);
    float detinv = 1.0f / (c * c - a * b);
    float s = -(e * c - d * b) * detinv;
    float u = -(e * a - d * c) * detinv;

    // Clamp the projections independently. The original does not test
    // for a zero determinant when the lines are parallel.
    if (s > 1.0f)
        s = 1.0f;
    else if (s < 0.0f)
        s = 0.0f;
    if (u > 1.0f)
        u = 1.0f;
    else if (u < 0.0f)
        u = 0.0f;
    vpul(e1, ls1, le1, s);
    vpul(e2, ls2, le2, u);
    return vdist(e1, e2);
}

V1 __fastcall CalcPlaneCut(const float* pn, const float* pp, const float* lp,
    const float* lv, float* cp, bool TwoSided)
{
    V1 ortholen = vdot(pn, lv);
    if (TwoSided)
    {
        if (ortholen < 0.00001f && ortholen > -0.00001f)
            return 0.0f;
    }
    else if (ortholen > 0.00001f)
        return 0.0f;
    if (ortholen == 0.0f)
        return 0.0f;
    V1 t = ((pp[0] - lp[0]) * pn[0] + (pp[1] - lp[1]) * pn[1] +
        (pp[2] - lp[2]) * pn[2]) / ortholen;
    if (t < 0.0001f)
        return 0.0f;
    cp[0] = lp[0] + lv[0] * t;
    cp[1] = lp[1] + lv[1] * t;
    cp[2] = lp[2] + lv[2] * t;
    return t;
}

inline bool __fastcall ChkInsideFaceWire(float* cp, float* lp, float* ln, float* rv0,
    float* rv1, float* rv2, bool TwoSided)
{
    float verts[9];
    V3 v1, v2, pn, pp;
    vcpy(verts, rv0 + 3);
    vcpy(verts + 3, rv1 + 3);
    vcpy(verts + 6, rv2 + 3);
    vsub(v1, verts + 3, verts);
    vsub(v2, verts + 6, verts);
    vcross(pn, v2, v1);
    if (VectorIsZero(pn))
        return false;
    vnorm(pn);
    vcpy(pp, verts);
    V1 t = CalcPlaneCut(pn, pp, lp, ln, cp, TwoSided);
    if (t == 0.0f)
        return false;
    if (!CheckCutInside(verts, pn, cp))
        return false;

    vnorm(v1);
    vnorm(v2);
    if (PointLineDist(verts, v1, cp) < 20.0f)
        return true;
    if (PointLineDist(verts, v2, cp) < 20.0f)
        return true;
    vsub(v1, verts + 3, verts + 6);
    vnorm(v1);
    if (PointLineDist(verts + 3, v1, cp) < 20.0f)
        return true;
    return false;
}

inline V1 __fastcall CalcPlaneCut(COLI* ColiPtr, float* pn, float* pp, float* lp, float* lv)
{
    V1 ortholen = vdot(pn, lv);
    if (ortholen >= 0.0f)
        return 0.0f;
    V1 t = ((pp[0] - lp[0]) * pn[0] + (pp[1] - lp[1]) * pn[1] +
        (pp[2] - lp[2]) * pn[2]) / ortholen;
    if (t < 0.0f || t >= ColiPtr->t)
        return 0.0f;
    ColiPtr->curcp[0] = lp[0] + lv[0] * t;
    ColiPtr->curcp[1] = lp[1] + lv[1] * t;
    ColiPtr->curcp[2] = lp[2] + lv[2] * t;
    ColiPtr->curt = t;
    return 1.0f;
}

// The triangle test uses scalar expressions, with no intermediate x87 stores
// from the general vsub and vcross helpers. The outputs here never alias inputs.
static inline void Difference(float* result, const float* a, const float* b)
{
    result[0] = a[0] - b[0];
    result[1] = a[1] - b[1];
    result[2] = a[2] - b[2];
}

static inline void Cross(float* result, const float* a, const float* b)
{
    const float yz = a[1] * b[2];
    result[0] = yz - a[2] * b[1];
    result[1] = a[2] * b[0] - a[0] * b[2];
    result[2] = a[0] * b[1] - a[1] * b[0];
}

bool __fastcall IntersectTriangleAndLine(const float* orig, const float* dir,
    const float* vert0, const float* vert1, const float* vert2, float& t, bool bBothSides)
{
    V3 edge1, edge2, tvec, pvec, qvec;
    Difference(edge1, vert1, vert0);
    Difference(edge2, vert2, vert0);
    Cross(pvec, dir, edge2);
    // Keeping the three products separate reproduces the VC6 evaluation order.
    const float detX = edge1[0] * pvec[0];
    const float detY = edge1[1] * pvec[1];
    const float detZ = edge1[2] * pvec[2];
    float det = detX + detY + detZ;
    if (!bBothSides && det > 0.0f)
        return false;
    if (det > -0.000001f && det < 0.000001f)
        return false;

    float roundoff = det * 0.0001f;
    Difference(tvec, orig, vert0);
    float u = vdot(tvec, pvec);
    float v;
    if (det < 0.0f)
    {
        if (u > -roundoff || u < det + roundoff)
            return false;
        Cross(qvec, tvec, edge1);
        v = vdot(dir, qvec);
        if (v > -roundoff || u + v < det + roundoff)
            return false;
    }
    else
    {
        if (u < -roundoff || u > det + roundoff)
            return false;
        Cross(qvec, tvec, edge1);
        v = vdot(dir, qvec);
        if (v < -roundoff || u + v > det + roundoff)
            return false;
    }
    t = vdot(edge2, qvec) / det;
    return true;
}

inline bool __fastcall ChkInsideFace(COLI* ColiPtr, float* lp, float* ln,
    float* rv0, float* rv1, float* rv2)
{
    float t;
    if (IntersectTriangleAndLine(lp, ln, rv0, rv1, rv2, t, ColiPtr->m_bBothSides)
        && t >= 0.0f && t < ColiPtr->t && t <= 1.0f)
    {
        ColiPtr->t = t;
        vcpy(ColiPtr->cp, lp);
        vaddscalar(ColiPtr->cp, ln, t);
        vcpy(ColiPtr->curcp, ColiPtr->cp);
        ColiPtr->curt = ColiPtr->t;
        return true;
    }
    return false;
}

static inline float Distance2D(float a, float b)
{
    if (b < 0.0f)
        return a;
    if (a < 0.0f)
        return b;
    return static_cast<float>(sqrt(a * a + b * b));
}

V1 __fastcall DistanceBoxAndPoint(const float* p0, const float* s0)
{
    V3 v1;
    v1[0] = static_cast<float>(fabs(p0[0])) - s0[0];
    v1[1] = static_cast<float>(fabs(p0[1])) - s0[1];
    v1[2] = static_cast<float>(fabs(p0[2])) - s0[2];
    V1 fLowestDistance;
    // The branch order also determines which signed offset survives inside.
    if (v1[0] < 0.0f)
        fLowestDistance = Distance2D(v1[1], v1[2]);
    else if (v1[1] < 0.0f)
        fLowestDistance = Distance2D(v1[0], v1[2]);
    else if (v1[2] < 0.0f)
        fLowestDistance = Distance2D(v1[1], v1[0]);
    else
        fLowestDistance = vlen(v1);
    return fLowestDistance;
}

static inline void KeepCloser(V1& best, V1 fDistance)
{
    if (best > fDistance)
        best = fDistance;
}

V1 __fastcall DistanceTriangleAndPoint(const float* lp, const float* pn,
    const float* rv0, const float* rv1, const float* rv2)
{
    float t;
    if (IntersectTriangleAndLine(lp, pn, rv0, rv1, rv2, t, true))
    {
        t = static_cast<float>(fabs(t));
        return t * t;
    }

    V3 v0, v1, v2, v3;
    V1 fSmallestDistance = 1.0e38f;

    // Reuse the two point offsets as the projection advances to the next edge.
    vsub(v0, rv1, rv0);
    vsub(v2, lp, rv0);
    vsub(v3, lp, rv1);
    if (vdot(v0, v2) > 0.0f && vdot(v0, v3) < 0.0f)
    {
        vnorm(v0);
        vcross(v1, v2, v0);
        fSmallestDistance = vlen2(v1);
    }

    vsub(v0, rv2, rv1);
    vsub(v2, lp, rv2);
    if (vdot(v0, v3) > 0.0f && vdot(v0, v2) < 0.0f)
    {
        vnorm(v0);
        vcross(v1, v3, v0);
        KeepCloser(fSmallestDistance, vlen2(v1));
    }

    vsub(v0, rv0, rv2);
    vsub(v3, lp, rv0);
    if (vdot(v0, v2) > 0.0f && vdot(v0, v3) < 0.0f)
    {
        vnorm(v0);
        vcross(v1, v2, v0);
        KeepCloser(fSmallestDistance, vlen2(v1));
    }

    vsub(v0, lp, rv1);
    KeepCloser(fSmallestDistance, vlen2(v0));
    KeepCloser(fSmallestDistance, vlen2(v2));
    KeepCloser(fSmallestDistance, vlen2(v3));
    return fSmallestDistance;
}

template<class T>
inline void swapvalues(T& t1, T& t2)
{
    T tmp = t1;
    t1 = t2;
    t2 = tmp;
}

inline int __fastcall ChkInsideBox(const float* BoxMin, const float* BoxMax,
    const float* RayStart, const float* RayDirection)
{
    V3 InvRayDelta, Near, Far;
    InvRayDelta[0] = 1.0f / RayDirection[0];
    InvRayDelta[1] = 1.0f / RayDirection[1];
    InvRayDelta[2] = 1.0f / RayDirection[2];
    Near[0] = (BoxMin[0] - RayStart[0]) * InvRayDelta[0];
    Near[1] = (BoxMin[1] - RayStart[1]) * InvRayDelta[1];
    Near[2] = (BoxMin[2] - RayStart[2]) * InvRayDelta[2];
    Far[0] = (BoxMax[0] - RayStart[0]) * InvRayDelta[0];
    Far[1] = (BoxMax[1] - RayStart[1]) * InvRayDelta[1];
    Far[2] = (BoxMax[2] - RayStart[2]) * InvRayDelta[2];
    if (Near[0] > Far[0])
        swapvalues(Near[0], Far[0]);
    if (Near[1] > Far[1])
        swapvalues(Near[1], Far[1]);
    if (Near[2] > Far[2])
        swapvalues(Near[2], Far[2]);
    float a = Near[0] > Near[1] && Near[0] > Near[2] ?
        Near[0] : Near[1] > Near[2] ? Near[1] : Near[2];
    float b = Far[0] < Far[1] && Far[0] < Far[2] ?
        Far[0] : Far[1] < Far[2] ? Far[1] : Far[2];
    return a < b ? 1 : 0;
}

inline void __fastcall trinorm(float* n0, float* v0, float* v1, float* v2)
{
    V3 v3, v4;
    vsub(v3, v1, v0);
    vsub(v4, v2, v0);
    vcross(n0, v4, v3);
    if (!VectorIsZero(n0))
        vnorm(n0);
    else
        vset(n0, 0.0f, 0.0f, 1.0f);
}

inline void __fastcall sqrnorms(float* n0, float* v0, float* v1, float* v2, float* v3)
{
    trinorm(n0, v0, v1, v2);
    trinorm(n0 + 3, v2, v3, v0);
}

int __fastcall DVFitElip(float* v1, float minasizx, float minasizy,
    float maxasizx, float maxasizy, float* stat)
{
    vnorm(v1);
    float x = v1[0];
    float y = v1[1];
    float asizx = x > 0.0f ? maxasizx : minasizx;
    float asizy = y > 0.0f ? maxasizy : minasizy;
    float elipx = x / asizx;
    float elipy = y / asizy;
    // The zero-X case keeps angle zero, even when Y is nonzero.
    float a = 0.0f;
    if (elipx != 0.0f)
        a = atan(fabs(elipy) / fabs(elipx));
    float ex = asizx * cos(a);
    float ey = asizy * sin(a);
    float limit = sqrt(ex * ex + ey * ey);
    float angle = ACOS(v1[2]);
    if (angle > limit)
    {
        float sinl = sin(limit);
        v1[2] = 0.0f;
        vnorm(v1);
        v1[0] *= sinl;
        v1[1] *= sinl;
        v1[2] = cos(limit);
        vnorm(v1);
        if (stat)
            *stat = 1.0f;
        return 1;
    }
    if (stat)
        *stat = angle / limit;
    return 0;
}

// The earlier PC diagnostics at extpolymath.cpp lines 603 to 628
// return true when they detect a bad length or axis. SLUS omits the logs.
inline bool __fastcall VerifyQuat(float* q0)
{
    bool Res = false;
    float length = static_cast<float>(sqrt(q0[0] * q0[0] + q0[1] * q0[1] +
        q0[2] * q0[2] + q0[3] * q0[3]));
    float l = static_cast<float>(fabs(length - 1.0f));
    if (l > 0.0001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Quat Len %f Sucks", l);
#endif
        Res = true;
    }
    return Res;
}

inline bool __fastcall VerifyMat(const float* Mat)
{
    bool Res = false;
    if (static_cast<float>(fabs(vlen(Mat + 6) - 1.0f)) > 0.0001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Mat Len %f XA Sucks\n", vlen(Mat + 6));
#endif
        Res = true;
    }
    if (static_cast<float>(fabs(vlen(Mat + 3) - 1.0f)) > 0.0001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Mat Len %f YA Sucks\n", vlen(Mat + 3));
#endif
        Res = true;
    }
    if (static_cast<float>(fabs(vlen(Mat) - 1.0f)) > 0.0001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Mat Len %f ZA Sucks\n", vlen(Mat));
#endif
        Res = true;
    }
    V3 v0;
    vcross(v0, Mat + 3, Mat);
    V1 l = vdot(v0, Mat + 6);
    if (l < 0.999f || l > 1.001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Mat Dot %f XA Sucks\n", l);
#endif
        Res = true;
    }
    vcross(v0, Mat, Mat + 6);
    l = vdot(v0, Mat + 3);
    if (l < 0.999f || l > 1.001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Mat Dot %f YA Sucks\n", l);
#endif
        Res = true;
    }
    vcross(v0, Mat + 6, Mat + 3);
    l = vdot(v0, Mat);
    if (l < 0.999f || l > 1.001f)
    {
#ifdef _DEBUG
        g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("Mat Dot %f ZA Sucks\n", l);
#endif
        Res = true;
    }
    return Res;
}

int __fastcall ClipFace(float* dst, const float* pos, const float* norm,
    const float* src, int nrcds)
{
    V3 first, dv;
    // Later passes write one vertex behind the input. Preserve the closing vertex.
    vcpy(first, src);
    int newnrcds = 0;
    vsub(dv, first, pos);
    float d = vdot(dv, norm);
    nrcds *= 3;
    for (int a = 0; a != nrcds; a += 3)
    {
        if (d >= 0.0f)
        {
            vcpy(dst, src + a);
            dst += 3;
            ++newnrcds;
        }
        int nexta = a + 3;
        const float* v = nexta == nrcds ? first : src + nexta;
        vsub(dv, v, pos);
        float nextd = vdot(dv, norm);
        if ((d >= 0.0f && nextd < 0.0f) || (d < 0.0f && nextd >= 0.0f))
        {
            vsub(dst, src + a, v);
            vscalar(dst, nextd / (nextd - d));
            vadd(dst, v);
            dst += 3;
            ++newnrcds;
        }
        d = nextd;
    }
    return newnrcds;
}

float __fastcall ClipLinePlane(float* v, const float* planepos, const float* planenorm,
    const float* linepos, const float* linevect)
{
    FV3 vD;
    vsub(vD, linepos, planepos);
    float s = vdot(linevect, planenorm);
    if (s == 0.0f)
    {
        vset(v, 1.0e38f, 1.0e38f, 1.0e38f);
        return 1.0e38f;
    }
    s = -vdot(vD, planenorm) / s;
    vscalar(v, linevect, s);
    vadd(v, linepos);
    return s;
}

static inline void EdgeNormal(float* facenorm, float* v, const float* first, const float* next,
    const float* planenorm)
{
    vsub(v, first, next);
    vcross(facenorm, planenorm, v);
}

int __fastcall MakeInclusivePolygon(float* dst, const float* src1, int nrcds1,
    const float* src2, int nrcds2, const float* planenorm)
{
    if (!nrcds1)
        return 0;
    if (!nrcds2)
        return 0;
    const float* first = src1;
    // Each clipping pass starts one vertex earlier in the output buffer.
    dst += 3 * (nrcds1 - 1);
    V3 facenorm, v;
    EdgeNormal(facenorm, v, src1, src1 + 3, planenorm);
    nrcds2 = ClipFace(dst, src1, facenorm, src2, nrcds2);
    src1 += 3;
    for (int a = 1; a != nrcds1 && nrcds2; ++a)
    {
        V3 facenorm, v;
        const float* next = src1 + 3;
        if (a == nrcds1 - 1)
            next = first;
        EdgeNormal(facenorm, v, src1, next, planenorm);
        nrcds2 = ClipFace(dst - 3, src1, facenorm, dst, nrcds2);
        src1 += 3;
        dst -= 3;
    }
    return nrcds2;
}

struct casttexdat
{
    V3 pos;
    float q;
};

int __fastcall ClipFaceTex(casttexdat* dst, float* texdst, float* pos, float* norm,
    casttexdat* src, float* texsrc, int nrcds);

inline int __fastcall MakeInclusivePolygonTex(casttexdat* dst, float* texdst, float* src1,
    int nrcds1, casttexdat* src2, float* texsrc2, int nrcds2, float* planenorm)
{
    if (!nrcds1)
        return 0;
    if (!nrcds2)
        return 0;
    float* first = src1;
    dst += nrcds1 - 1;
    texdst += 2 * (nrcds1 - 1);
    V3 facenorm, v;
    EdgeNormal(facenorm, v, src1, src1 + 3, planenorm);
    nrcds2 = ClipFaceTex(dst, texdst, src1, facenorm, src2, texsrc2, nrcds2);
    src1 += 3;
    for (int a = 1; a != nrcds1 && nrcds2; ++a)
    {
        V3 facenorm, v;
        float* next = src1 + 3;
        if (a == nrcds1 - 1)
            next = first;
        EdgeNormal(facenorm, v, src1, next, planenorm);
        nrcds2 = ClipFaceTex(dst - 1, texdst - 2, src1, facenorm, dst, texdst, nrcds2);
        src1 += 3;
        --dst;
        texdst -= 2;
    }
    return nrcds2;
}

inline int __fastcall ClipFaceTex(casttexdat* dst, float* texdst, float* pos, float* norm,
    casttexdat* src, float* texsrc, int nrcds)
{
    // Later passes write one vertex behind the input. Preserve the closing
    // position, q and both texture coordinates before the first write.
    V3 first;
    vcpy(first, src->pos);
    float firstq = src->q;
    V2 texfirst;
    texfirst[0] = texsrc[0];
    texfirst[1] = texsrc[1];
    int newnrcds = 0;
    V3 dv;
    vsub(dv, first, pos);
    float d = vdot(dv, norm);
    for (int a = 0; a != nrcds; ++a)
    {
        if (d >= 0.0f)
        {
            vcpy(dst->pos, src[a].pos);
            dst->q = src[a].q;
            texdst[0] = texsrc[2 * a];
            texdst[1] = texsrc[2 * a + 1];
            ++dst;
            texdst += 2;
            ++newnrcds;
        }
        int nexta = a + 1;
        float* v;
        float q;
        float* texv;
        if (nexta != nrcds)
        {
            v = src[nexta].pos;
            q = src[nexta].q;
            texv = texsrc + 2 * nexta;
        }
        else
        {
            v = first;
            q = firstq;
            texv = texfirst;
        }
        vsub(dv, v, pos);
        float nextd = vdot(dv, norm);
        if ((d >= 0.0f && nextd < 0.0f) || (d < 0.0f && nextd >= 0.0f))
        {
            float t = nextd / (nextd - d);
            vsub(dst->pos, src[a].pos, v);
            vscalar(dst->pos, t);
            vadd(dst->pos, v);
            dst->q = (src[a].q - q) * t + q;
            ++dst;
            v2sub(texdst, texsrc + 2 * a, texv);
            v2scalar(texdst, t);
            v2add(texdst, texv);
            texdst += 2;
            ++newnrcds;
        }
        d = nextd;
    }
    return newnrcds;
}

inline int __fastcall ClipCxPolyPlane(V3p* Dst, V3p const* Src, int Cnt, V3p* Clip, const float* PEq)
{
    float t1, t2;
    int pnts = 0;
    t1 = vdot(*Src, PEq) + PEq[3];
    // SLUS and all three earlier Windows images advance Src only here.
    ++Src;
    for (int i = 0; i < Cnt; ++i)
    {
        t2 = vdot(Src[0], PEq) + PEq[3];
        if (t1 < 0.0f)
        {
            if (!(t2 < 0.0f))
            {
                vpul(*Clip, Src[-1], Src[0], t1 / (t1 - t2));
                *Dst++ = *Clip++;
                ++pnts;
            }
        }
        else
        {
            *Dst++ = Src[-1];
            ++pnts;
            if (t2 < 0.0f)
            {
                vpul(*Clip, Src[0], Src[-1], t2 / (t2 - t1));
                *Dst++ = *Clip++;
                ++pnts;
            }
        }
        t1 = t2;
    }
    return pnts;
}

inline int __fastcall CxPolySubCxPoly(float** Dst, float* Src1, int NrCds1,
    float* Src2, int NrCds2, int Adder)
{
    if (NrCds1 < 3 || NrCds2 < 3)
        return 0;
    V3 n, en, d1, d2;
    float* ptr1;
    float* ptr2;
    int indx1, indx2;
    int tcnt = 0;
    vsub(d1, Src1, Src1 + Adder);
    vsub(d2, Src1 + Adder * 2, Src1 + Adder);
    vcross(n, d1, d2);

    ptr1 = Src1;
    int inside = 1;
    for (int i = 0; i < NrCds1; ++i)
    {
        if (i != NrCds1 - 1)
            vsub(d1, ptr1 + Adder, ptr1);
        else
            vsub(d1, Src1, ptr1);
        vcross(en, d1, n);
        ptr2 = Src2;
        for (int j = 0; j < NrCds2; ++j)
        {
            vsub(d2, ptr2, ptr1);
            if (vdot(en, d2) < 0.0f)
            {
                inside = 0;
                break;
            }
            ptr2 += Adder;
        }
        ptr1 += Adder;
    }
    // Only subdivide when every vertex of Src2 lies inside Src1.
    if (inside)
    {
        vsub(d1, Src2 + Adder, Src2);
        vcross(en, n, d1);
        ptr1 = Src1;
        for (indx1 = 0; indx1 < NrCds1; ++indx1)
        {
            vsub(d1, ptr1, Src2);
            if (vdot(d1, en) > 0.0f)
                break;
            ptr1 += Adder;
        }

        ptr2 = Src2;
        indx2 = 0;
        // The original counts only triangles emitted as ptr2 advances.
        while (NrCds1--)
        {
            vsub(d1, ptr1, ptr2);
            while (vdot(d1, en) > 0.0f)
            {
                *Dst++ = ptr1;
                *Dst++ = ptr2;
                if (++indx2 != NrCds2)
                    ptr2 += Adder;
                else
                    ptr2 = Src2;
                *Dst++ = ptr2;
                ++tcnt;
                vsub(d2, ptr2, Dst[-2]);
                vcross(en, n, d2);
            }
            *Dst++ = ptr1;
            *Dst++ = ptr2;
            if (indx1 != NrCds1)
                ptr1 += Adder;
            else
                ptr1 = Src1;
            *Dst++ = ptr1;
        }
    }
    return tcnt;
}

inline int __fastcall ProjectPolyOnPoly(float* receivepoly, float* norm, int nr1,
    float* castpoly, int nr2, float* ProjectPos)
{
    // The clipping passes work backwards through the same scratch array.
    float dst[300];
    float* castpolyafterclip1 = dst + 19 * 3;
    float* castpolyafterclip = dst + 18 * 3;
    V3 dv0;
    vsub(dv0, ProjectPos, receivepoly);
    if (vdot(dv0, norm) <= 0.0f)
        return 0;
    int nrcdsafterclip = ClipFace(castpolyafterclip1, receivepoly, norm, castpoly, nr2);
    if (!nrcdsafterclip)
        return 0;

    V3 norm1, LightPos1;
    vneg(norm1, norm);
    vcpy(LightPos1, norm1);
    vscalar(LightPos1, 0.01f);
    vadd(LightPos1, ProjectPos);
    nrcdsafterclip = ClipFace(castpolyafterclip, LightPos1, norm1, castpolyafterclip1, nrcdsafterclip);
    if (!nrcdsafterclip)
        return 0;

    for (int a = 0; a != nrcdsafterclip; ++a)
    {
        V3 v;
        vsub(v, castpolyafterclip + 3 * a, ProjectPos);
        ClipLinePlane(castpolyafterclip + 3 * a, receivepoly, norm, ProjectPos, v);
    }
    return MakeInclusivePolygon(dst, receivepoly, nr1, castpolyafterclip, nrcdsafterclip, norm);
}

float __fastcall PolyArea(const float* pVerts, int nrVerts)
{
    V3 v = {0, 0, 0};
    for (int a = 0; a != nrVerts; ++a)
    {
        V3 temp;
        int next = a + 1;
        if (next == nrVerts)
            next = 0;
        vcross(temp, pVerts + next * 3, pVerts + a * 3);
        vadd(v, temp);
    }
    return vlen(v) * 0.5f;
}

// SLUS 0x3e4240 indexes six oriented faces in the order -X, +Y, +Z,
// +X, -Y, -Z. Corner 0 is opposite corner 6. The third argument is
// unused there. Both Windows images retain the table in writable data.
// Only the data has a Windows placement. The signature is provisional.
int* __fastcall PointBoxOutline(const float* Point, const float* BC, const float* M0)
{
#define NO_OUTLINE { -1, -1, -1, -1, -1, -1 }
    static int OutlineTable[64][6] =
    {
        // No opposite faces selected (bits 3..5 clear).
        NO_OUTLINE,
        { 0, 3, 7, 4, -1, -1 },
        { 4, 5, 1, 0, -1, -1 },
        { 4, 5, 1, 0, 3, 7 },
        { 0, 1, 2, 3, -1, -1 },
        { 4, 0, 1, 2, 3, 7 },
        { 0, 4, 5, 1, 2, 3 },
        { 4, 5, 1, 2, 3, 7 },
        // +X
        { 1, 5, 6, 2, -1, -1 }, NO_OUTLINE,
        { 0, 4, 5, 6, 2, 1 }, NO_OUTLINE,
        { 0, 1, 5, 6, 2, 3 }, NO_OUTLINE,
        { 0, 4, 5, 6, 2, 3 }, NO_OUTLINE,
        // -Y
        { 3, 2, 6, 7, -1, -1 }, { 4, 0, 3, 2, 6, 7 },
        NO_OUTLINE, NO_OUTLINE,
        { 0, 1, 2, 6, 7, 3 }, { 4, 0, 1, 2, 6, 7 },
        NO_OUTLINE, NO_OUTLINE,
        // +X, -Y
        { 1, 5, 6, 7, 3, 2 }, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE,
        { 0, 1, 5, 6, 7, 3 }, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE,
        // -Z
        { 5, 4, 7, 6, -1, -1 },
        { 5, 4, 0, 3, 7, 6 },
        { 1, 0, 4, 7, 6, 5 },
        { 5, 1, 0, 3, 7, 6 },
        NO_OUTLINE, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE,
        // +X, -Z
        { 1, 5, 4, 7, 6, 2 }, NO_OUTLINE,
        { 1, 0, 4, 7, 6, 2 }, NO_OUTLINE,
        NO_OUTLINE, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE,
        // -Y, -Z
        { 5, 4, 7, 3, 2, 6 }, { 4, 0, 3, 2, 6, 5 },
        NO_OUTLINE, NO_OUTLINE,
        NO_OUTLINE, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE,
        // +X, -Y, -Z
        { 1, 5, 4, 7, 3, 2 }, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE,
        NO_OUTLINE, NO_OUTLINE, NO_OUTLINE, NO_OUTLINE
    };
#undef NO_OUTLINE

    int sides = 0;
    if (Point[0] < BC[0]) sides |= 1;
    if (Point[1] > BC[1]) sides |= 2;
    if (Point[2] > BC[2]) sides |= 4;
    if (Point[0] > BC[18]) sides |= 8;
    if (Point[1] < BC[19]) sides |= 16;
    if (Point[2] < BC[20]) sides |= 32;
    return OutlineTable[sides];
}

static inline float CornerPlaneDistance(const float* normal, const float* point, const float* corner)
{
    return (point[0] - corner[0]) * normal[0] +
        (point[1] - corner[1]) * normal[1] +
        (point[2] - corner[2]) * normal[2];
}

inline bool __fastcall BoxInVolume(const float* Corners, const float* Normals, int NrCorners,
    const float* P0, const float* M0, const float* S0)
{
    float BC[24];
    M33 m;
    vset(m + 6, S0[0], 0.0f, 0.0f);
    vset(m + 3, 0.0f, S0[1], 0.0f);
    vset(m, 0.0f, 0.0f, S0[2]);
    vmmul(m + 6, M0);
    vmmul(m + 3, M0);
    vmmul(m, M0);

    // Test the first corner before constructing the seven others.
    vsub(BC, P0, m + 6);
    vsub(BC, m + 3);
    vsub(BC, m);
    int i, j;
    for (i = 0; i < NrCorners * 3; i += 3)
        if (CornerPlaneDistance(Normals + i, BC, Corners + i) > 0.0f)
            break;
    if (i == NrCorners * 3)
        return true;

    vscalar(m + 6, 2.0f);
    vscalar(m + 3, 2.0f);
    vscalar(m, 2.0f);
    vadd(BC + 3, BC, m + 6);
    vadd(BC + 6, BC + 3, m + 3);
    vadd(BC + 9, BC, m + 3);
    vadd(BC + 12, BC, m);
    vadd(BC + 15, BC + 12, m + 6);
    vadd(BC + 18, BC + 15, m + 3);
    vadd(BC + 21, BC + 12, m + 3);
    for (; i < NrCorners * 3; i += 3)
    {
        for (j = 0; j < 24; j += 3)
            if (CornerPlaneDistance(Normals + i, BC + j, Corners + i) < 0.0f)
                break;
        if (j == 24)
            return false;
    }
    return true;
}
