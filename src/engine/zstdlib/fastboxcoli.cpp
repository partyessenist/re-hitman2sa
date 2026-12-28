#include "engine/geomsbase/exgeomflags.h"
#include "fastboxcoli.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/system/module_debug.h"
#include "extpolymath.h"
#include "reftab.h"
#include "zmath.h"
#include "zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/system/module_new.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "zbasegeom.h"
#include "engine/geomsbase/zgate.h"

// SLUS FDR 1776 gives these eight routines internal linkage. The box
// test maps its vertices to a cube with half-extent 0.5. check_line and
// t_c_intersection return zero for an intersection and one for rejection.
struct Point3
{
    float x, y, z;
};

struct Triangle3
{
    Point3 v1, v2, v3;
};

static int __fastcall face_plane(Point3 p)
{
    int outcode = 0;
    if (p.x > 0.5f) outcode |= 1;
    if (p.x < -0.5f) outcode |= 2;
    if (p.y > 0.5f) outcode |= 4;
    if (p.y < -0.5f) outcode |= 8;
    if (p.z > 0.5f) outcode |= 16;
    if (p.z < -0.5f) outcode |= 32;
    return outcode;
}

static int __fastcall bevel_2d(Point3 p)
{
    int outcode = 0;
    if (p.x + p.y > 1.0f) outcode |= 1;
    if (p.x - p.y > 1.0f) outcode |= 2;
    if (-p.x + p.y > 1.0f) outcode |= 4;
    if (-p.x - p.y > 1.0f) outcode |= 8;
    if (p.x + p.z > 1.0f) outcode |= 16;
    if (p.x - p.z > 1.0f) outcode |= 32;
    if (-p.x + p.z > 1.0f) outcode |= 64;
    if (-p.x - p.z > 1.0f) outcode |= 128;
    if (p.y + p.z > 1.0f) outcode |= 256;
    if (p.y - p.z > 1.0f) outcode |= 512;
    if (-p.y + p.z > 1.0f) outcode |= 1024;
    if (-p.y - p.z > 1.0f) outcode |= 2048;
    return outcode;
}

static int __fastcall bevel_3d(Point3 p)
{
    int outcode = 0;
    if (p.x + p.y + p.z > 1.5f) outcode |= 1;
    if (p.x + p.y - p.z > 1.5f) outcode |= 2;
    if (p.x - p.y + p.z > 1.5f) outcode |= 4;
    if (p.x - p.y - p.z > 1.5f) outcode |= 8;
    if (-p.x + p.y + p.z > 1.5f) outcode |= 16;
    if (-p.x + p.y - p.z > 1.5f) outcode |= 32;
    if (-p.x - p.y + p.z > 1.5f) outcode |= 64;
    if (-p.x - p.y - p.z > 1.5f) outcode |= 128;
    return outcode;
}

static int __fastcall check_point(Point3 p1, Point3 p2, float alpha, int mask)
{
    Point3 plane_point;
    plane_point.x = alpha * (p1.x - p2.x) + p2.x;
    plane_point.y = alpha * (p1.y - p2.y) + p2.y;
    plane_point.z = alpha * (p1.z - p2.z) + p2.z;
    return face_plane(plane_point) & mask;
}

static int __fastcall check_line(Point3 p1, Point3 p2, int outcode_diff)
{
    // Each low bit selects a face. Exclude that face from the test of
    // the interpolated point and require all five other bounds.
    if ((outcode_diff & 1) && fast_fabs(p1.x - p2.x) > 0.1f &&
        !check_point(p1, p2, (0.5f - p2.x) / (p1.x - p2.x), 0x3e))
        return 0;
    if ((outcode_diff & 2) && fast_fabs(p1.x - p2.x) > 0.1f &&
        !check_point(p1, p2, (-0.5f - p2.x) / (p1.x - p2.x), 0x3d))
        return 0;
    if ((outcode_diff & 4) && fast_fabs(p1.y - p2.y) > 0.1f &&
        !check_point(p1, p2, (0.5f - p2.y) / (p1.y - p2.y), 0x3b))
        return 0;
    if ((outcode_diff & 8) && fast_fabs(p1.y - p2.y) > 0.1f &&
        !check_point(p1, p2, (-0.5f - p2.y) / (p1.y - p2.y), 0x37))
        return 0;
    if ((outcode_diff & 16) && fast_fabs(p1.z - p2.z) > 0.1f &&
        !check_point(p1, p2, (0.5f - p2.z) / (p1.z - p2.z), 0x2f))
        return 0;
    if ((outcode_diff & 32) && fast_fabs(p1.z - p2.z) > 0.1f &&
        !check_point(p1, p2, (-0.5f - p2.z) / (p1.z - p2.z), 0x1f))
        return 0;
    return 1;
}

static int __fastcall t_c_intersection(Triangle3 t)
{
    // Reject a shared separating plane before testing any edges.
    int v1_test = face_plane(t.v1);
    if (!v1_test) return 0;
    int v2_test = face_plane(t.v2);
    if (!v2_test) return 0;
    int v3_test = face_plane(t.v3);
    if (!v3_test) return 0;
    if (v1_test & v2_test & v3_test)
        return 1;

    v1_test |= bevel_2d(t.v1) << 8;
    v2_test |= bevel_2d(t.v2) << 8;
    v3_test |= bevel_2d(t.v3) << 8;
    if (v1_test & v2_test & v3_test)
        return 1;

    // The top byte can include the sign bit.
    v1_test |= static_cast<unsigned int>(bevel_3d(t.v1)) << 24;
    v2_test |= static_cast<unsigned int>(bevel_3d(t.v2)) << 24;
    v3_test |= static_cast<unsigned int>(bevel_3d(t.v3)) << 24;
    if (v1_test & v2_test & v3_test)
        return 1;

    if (!(v1_test & v2_test) && !check_line(t.v1, t.v2, v1_test | v2_test))
        return 0;
    if (!(v1_test & v3_test) && !check_line(t.v1, t.v3, v1_test | v3_test))
        return 0;
    if (!(v2_test & v3_test) && !check_line(t.v2, t.v3, v2_test | v3_test))
        return 0;

    // No edge crossed a face. Check all four body diagonals.
    V3 vert0, vert1, vert2;
    vset(vert0, t.v1.x, t.v1.y, t.v1.z);
    vset(vert1, t.v2.x, t.v2.y, t.v2.z);
    vset(vert2, t.v3.x, t.v3.y, t.v3.z);
    float tt;
    V3 orig, dir;
    vset(orig, -0.5f, -0.5f, -0.5f);
    vset(dir, 1.0f, 1.0f, 1.0f);
    if (IntersectTriangleAndLine(orig, dir, vert0, vert1, vert2, tt, true) &&
        tt > -0.01f && tt < 1.01f)
        return 0;
    vset(orig, 0.5f, -0.5f, -0.5f);
    vset(dir, -1.0f, 1.0f, 1.0f);
    if (IntersectTriangleAndLine(orig, dir, vert0, vert1, vert2, tt, true) &&
        tt > -0.01f && tt < 1.01f)
        return 0;
    vset(orig, 0.5f, 0.5f, -0.5f);
    vset(dir, -1.0f, -1.0f, 1.0f);
    if (IntersectTriangleAndLine(orig, dir, vert0, vert1, vert2, tt, true) &&
        tt > -0.01f && tt < 1.01f)
        return 0;
    // The last lower limit is a double in the earlier Windows copies.
    vset(orig, -0.5f, 0.5f, -0.5f);
    vset(dir, 1.0f, -1.0f, 1.0f);
    if (IntersectTriangleAndLine(orig, dir, vert0, vert1, vert2, tt, true) &&
        tt > -0.01 && tt < 1.01f)
        return 0;
    return 1;
}

static bool __fastcall PointInsideUnitCube(float* v)
{
    return fast_fabs(v[0]) < 0.5f && fast_fabs(v[1]) < 0.5f && fast_fabs(v[2]) < 0.5f;
}

static bool __fastcall TriangleBoxIntersection(float* vCenter, float* vSize,
    float* v1_0, float* v2_0, float* v3_0)
{
    if (vSize[0] < 0.0000001f || vSize[1] < 0.0000001f || vSize[2] < 0.0000001f)
        return false;

    V3 v1, v2, v3, invSize;
    vsub(v1, v1_0, vCenter);
    vsub(v2, v2_0, vCenter);
    vsub(v3, v3_0, vCenter);

    vset(invSize, 0.5f / vSize[0], 0.5f / vSize[1], 0.5f / vSize[2]);
    v1[0] *= invSize[0];
    v2[0] *= invSize[0];
    v3[0] *= invSize[0];
    v1[1] *= invSize[1];
    v2[1] *= invSize[1];
    v3[1] *= invSize[1];
    v1[2] *= invSize[2];
    v2[2] *= invSize[2];
    v3[2] *= invSize[2];

    if (PointInsideUnitCube(v1) || PointInsideUnitCube(v2) || PointInsideUnitCube(v3))
        return true;

    Triangle3 t;
    t.v1.x = v1[0]; t.v1.y = v1[1]; t.v1.z = v1[2];
    t.v2.x = v2[0]; t.v2.y = v2[1]; t.v2.z = v2[2];
    t.v3.x = v3[0]; t.v3.y = v3[1]; t.v3.z = v3[2];
    return !t_c_intersection(t);
}

#include "matrix_inverse.inl"

bool __fastcall IntersectTriangleAndLine3(float* vRes, float& t, const float* vStart,
    const float* vLine, const float* pVert0, const float* mInv, bool bBothSides)
{
    float den = vLine[0] * mInv[2] + vLine[1] * mInv[5] + vLine[2] * mInv[8];
    if (!bBothSides && den > 0.0f)
        return false;
    if (den > -0.000001f && den < 0.000001f)
        return false;
    V3 vStartLocal;
    vsub(vStartLocal, vStart, pVert0);
    float num = vStartLocal[0] * mInv[2] + vStartLocal[1] * mInv[5] + vStartLocal[2] * mInv[8];
    t = num * (-1.0f / den);
    if (t < 0.0f || t > 1.0f)
        return false;
    vaddscalar(vStartLocal, vLine, t);
    if (!InsideTriangle(vStartLocal, mInv))
        return false;
    vadd(vRes, vStartLocal, pVert0);
    return true;
}

ZFastBoxColi1::ZFastBoxColi1(ZTreeGroup* pGroup, float fExtraSpace, int lGeomConMask, bool bIgnoreNoHeroObjs)
{
    vset(m_vCen, 0.0f, 0.0f, 0.0f);
    vset(m_vSize, -1.0f, -1.0f, -1.0f);
    EnableExtendedMode(false);
    IgnoreMovingObjects(false);
    m_bBoxSet = false;
    m_pTreeGroup = pGroup;
    m_fExtraSpace = fExtraSpace;
    m_lGeomConMask = lGeomConMask;
    m_pFaceList = new REFTAB(64, (sizeof(SFastBoxColiTri) - 1) / sizeof(unsigned int));
    m_bIgnoreNoHeroObjs = bIgnoreNoHeroObjs;
    m_bUseDir = false;
    EnableGates(false);
}

inline ZFastBoxColi1::ZFastBoxColi1(ZTreeGroup* pGroup, float* vCen, float* m, float* vSize,
    float fExtraSpace, int lGeomConMask, V3p vDir, bool bIgnoreNoHeroObjs)
{
    vset(m_vCen, 0.0f, 0.0f, 0.0f);
    vset(m_vSize, -1.0f, -1.0f, -1.0f);
    EnableExtendedMode(false);
    IgnoreMovingObjects(false);
    m_lGeomConMask = lGeomConMask;
    m_fExtraSpace = fExtraSpace;
    m_pTreeGroup = pGroup;
    m_pFaceList = new REFTAB(64, (sizeof(SFastBoxColiTri) - 1) / sizeof(unsigned int));
    m_bIgnoreNoHeroObjs = bIgnoreNoHeroObjs;
    m_bUseDir = false;
    SetBox(vCen, m, vSize, true);
    if (vDir)
    {
        m_bUseDir = true;
        vcpy(m_vDir, vDir);
    }
    // SLUS clears this flag after SetBox. Earlier Windows has no gate
    // flag. Its value at the first GetFaces is unknown in this overload.
    EnableGates(false);
}

ZFastBoxColi1::~ZFastBoxColi1()
{
    delete m_pFaceList;
}

void ZFastBoxColi1::SetBox(float* vCen, float* m, float* vSize, bool bRefresh)
{
    m_bBoxSet = true;
    if (!bRefresh)
    {
        M33 m_local;
        V3 vNewSize_local, vNewCen_local, vNewMin, vNewMax;
        mmtmul(m_local, m, m_m);
        vcpy(vNewSize_local, vSize);
        TransformBox(m_local, vNewSize_local);
        vsub(vNewCen_local, vCen, m_vCen);
        vmtmul(vNewCen_local, m_local);
        REH2_BOUNDS_FROM_CENTER(vNewMin, vNewMax, vNewCen_local, vNewSize_local);
        if (vNewMin[0] >= -m_vSize[0] && vNewMax[0] <= m_vSize[0] &&
            vNewMin[1] >= -m_vSize[1] && vNewMax[1] <= m_vSize[1] &&
            vNewMin[2] >= -m_vSize[2] && vNewMax[2] <= m_vSize[2])
            return;
    }
    vcpy(m_vCen, vCen);
    mcpy(m_m, m);
    vcpy(m_vSize, vSize);
    V3 vExtra = {m_fExtraSpace, m_fExtraSpace, m_fExtraSpace};
    vadd(m_vSize, vExtra);
    Update();
}

bool ZFastBoxColi1::ChkLineColi(float* vStart, float* vLine, bool bTwoSided)
{
    if (!m_bBoxSet || !m_pFaceList)
        return false;
    RefRun RRun;
    m_pFaceList->RunInitNxtRef(&RRun);
    while (REF* pRef = m_pFaceList->RunNxtRefPtr(&RRun))
    {
        SFastBoxColiTri* tri = reinterpret_cast<SFastBoxColiTri*>(pRef);
        V3 hit;
        float time;
        if (IntersectTriangleAndLine3(hit, time, vStart, vLine, tri->m_avVerts[0], tri->m_mTri, bTwoSided))
            return true;
    }
    return false;
}

void ZFastBoxColi1::GetFaces()
{
    char m_pMemBuffer[51200];
    if (m_bEnableGates)
    {
        ZBaseGeom* BaseGeoms[2048];
        unsigned int lNrBaseGeoms = g_pSysInterface->m_renderer->m_collision->GetGeomsInBox(
            BaseGeoms, BaseGeoms + 2048, GT_Gates, m_m, m_vCen, m_vSize, BaseGeomControl::HasGate, true, true, true);
        for (unsigned int a = 0; a != lNrBaseGeoms; ++a)
        {
            ZBaseGeom* pBaseGeom = BaseGeoms[a];
            const float* pVerts = static_cast<ZGATE*>(pBaseGeom->GetGeom())->GetVertices();
            V3 v1, v2, v3, v4;
            vcpy(v1, pVerts);
            vcpy(v2, pVerts + 3);
            vcpy(v3, pVerts + 6);
            vcpy(v4, pVerts + 9);
            pBaseGeom->GetRootPoint(v1);
            pBaseGeom->GetRootPoint(v2);
            pBaseGeom->GetRootPoint(v3);
            pBaseGeom->GetRootPoint(v4);
            if (!SameVector(v1, v2) && !SameVector(v1, v3) && !SameVector(v2, v3))
                AddFace(pBaseGeom, v1, v2, v3);
            if (!SameVector(v3, v4) && !SameVector(v3, v1) && !SameVector(v4, v1))
                AddFace(pBaseGeom, v3, v4, v1);
        }
    }

    unsigned int m_lNrStrips;
    if (!g_pSysInterface->m_renderer->m_collision->GetStripsInsideBox(
        &m_lNrStrips, m_pMemBuffer, sizeof(m_pMemBuffer), m_m, m_vCen, m_vSize, m_lGeomConMask, GT_StdObjs))
        ModuleDebugBreak();

    m_lNrTrisInAll = 0;
    ZRawStrip* pRawStrips = reinterpret_cast<ZRawStrip*>(m_pMemBuffer);
    for (unsigned int a = 0; a != m_lNrStrips; ++a)
    {
        ZBaseGeom* pBaseGeom = pRawStrips->m_pBaseGeom;
        float* pStripVertices = RawStripVertices(pRawStrips);
        unsigned int lStripLength = pRawStrips->m_lLength;
        // The transform and triangle loops advance separate cursors.
        float* point = RawStripVertices(pRawStrips);
        ZGEOM* geom = pBaseGeom->GetGeom();
        if (geom && m_bIgnoreMovingObjects && geom->m_events &&
            (geom->m_events->m_flags & ExGeomFlag::MovingObject))
        {
            pRawStrips = NextRawStrip(point, lStripLength);
            continue;
        }
        unsigned int c;
        for (c = 0; c != lStripLength; ++c, point += 3)
        {
            vmmul(point, m_m);
            vadd(point, m_vCen);
        }
        for (c = 0; c != lStripLength - 2; pStripVertices += 3, ++c)
        {
            const float* v1 = pStripVertices;
            if (!SameVector(v1, v1 + 3) && !SameVector(v1, v1 + 6) && !SameVector(v1 + 3, v1 + 6))
            {
                if (c & 1)
                    AddFace(pBaseGeom, v1 + 6, v1 + 3, v1);
                else
                    AddFace(pBaseGeom, v1, v1 + 3, v1 + 6);
            }
        }
        pRawStrips = NextRawStrip(pStripVertices, 2);
    }
}

__forceinline bool ZFastBoxColi1::SkipFace(const float* n, ZBaseGeom* pBaseGeom) const
{
    if (m_bUseDir && vdot(n, m_vDir) >= 0.0f)
        return true;
    if ((pBaseGeom->Control() & BaseGeomControl::HasGate) && !static_cast<ZGATE*>(pBaseGeom->GetGeom())->m_useCollisionQuad)
        return true;
    return false;
}

// Keep both matrices in the caller's frame for VC6.
static __forceinline bool BuildTriangleBasis(M33 m, M33 m2, const float* n,
    const float* pVert0, const float* pVert1, const float* pVert2)
{
    vsub(m, pVert1, pVert0);
    vsub(m + 3, pVert2, pVert0);
    vcpy(m + 6, n);
    return Invert3x3System(m2, m);
}

static __forceinline void StoreTriangle(SFastBoxColiTri& sTri, bool& bOK,
    REF rGeom, const float* m2, const float* n, bool copyOrigin, const bool& extended,
    const float* pVert0, const float* pVert1, const float* pVert2)
{
    sTri.m_rGeom = rGeom;
    mcpy(sTri.m_mTri, m2);
    vcpy(sTri.m_vTriNorm, n);
    if (copyOrigin || extended)
        vcpy(sTri.m_avVerts[0], pVert0);
    if (extended)
    {
        vcpy(sTri.m_avVerts[1], pVert1);
        vcpy(sTri.m_avVerts[2], pVert2);
        V3 w1, w2;
        vsub(w1, pVert1, pVert0);
        vsub(w2, pVert2, pVert0);
        vcross(sTri.m_avEdgePerps[1], n, w1);
        vcross(sTri.m_avEdgePerps[2], w2, n);
        vadd(sTri.m_avEdgePerps[0], sTri.m_avEdgePerps[1], sTri.m_avEdgePerps[2]);
        if (vlen2(sTri.m_avEdgePerps[1]) > 1e-9f)
            vnorm(sTri.m_avEdgePerps[1]);
        else
            bOK = false;
        // Preserve the x87 operand order of the last two length tests.
        if (sTri.m_avEdgePerps[2][1] * sTri.m_avEdgePerps[2][1] +
            sTri.m_avEdgePerps[2][0] * sTri.m_avEdgePerps[2][0] +
            sTri.m_avEdgePerps[2][2] * sTri.m_avEdgePerps[2][2] > 1e-9f)
            vnorm(sTri.m_avEdgePerps[2]);
        else
            bOK = false;
        vscalar(sTri.m_avEdgePerps[0], -1.0f);
        if (sTri.m_avEdgePerps[0][0] * sTri.m_avEdgePerps[0][0] +
            sTri.m_avEdgePerps[0][1] * sTri.m_avEdgePerps[0][1] +
            sTri.m_avEdgePerps[0][2] * sTri.m_avEdgePerps[0][2] > 1e-9f)
            vnorm(sTri.m_avEdgePerps[0]);
        else
            bOK = false;
    }
}

// SLUS 0x3E0990 returns success to the caller. With extended mode off
// it leaves the vertex array untouched. The list overload copies vertex 0.
inline bool ZFastBoxColi1::AddFace(SFastBoxColiTri* pTri, ZBaseGeom* pBaseGeom,
    const float* pVert0, const float* pVert1, const float* pVert2)
{
    V3 n;
    CalcNormal(n, pVert0, pVert1, pVert2);
    if (SkipFace(n, pBaseGeom))
        return false;

    REF rGeom = g_pSysInterface->m_engine->GeomPtrToRef(pBaseGeom);
    M33 m, m2;
    if (BuildTriangleBasis(m, m2, n, pVert0, pVert1, pVert2))
    {
        bool bOK = true;
        StoreTriangle(*pTri, bOK, rGeom, m2, n, false, m_bExtendedMode, pVert0, pVert1, pVert2);
        return bOK;
    }
    return false;
}

void ZFastBoxColi1::AddFace(ZBaseGeom* pBaseGeom, const float* pVert0, const float* pVert1, const float* pVert2)
{
    V3 n;
    CalcNormal(n, pVert0, pVert1, pVert2);
    if (SkipFace(n, pBaseGeom))
        return;

    REF rGeom = g_pSysInterface->m_engine->GeomPtrToRef(pBaseGeom);
    M33 m, m2;
    if (BuildTriangleBasis(m, m2, n, pVert0, pVert1, pVert2))
    {
        SFastBoxColiTri sTri;
        bool bOK = true;
        StoreTriangle(sTri, bOK, rGeom, m2, n, true, m_bExtendedMode, pVert0, pVert1, pVert2);
        if (bOK)
        {
            SFastBoxColiTri* pTri = reinterpret_cast<SFastBoxColiTri*>(
                m_pFaceList->Add(0) - 1);
            *pTri = sTri;
        }
    }
}

inline void ZFastBoxColi1::Update()
{
    if (m_bBoxSet)
    {
        m_pFaceList->Clear();
        GetFaces();
    }
}
