#ifndef REH2_FASTBOXCOLI_H
#define REH2_FASTBOXCOLI_H

#include "engine/ref.h"
#include "zmath_types.h"

class REFTAB;
class ZBaseGeom;
class ZTreeGroup;

#pragma pack(push, 1)
struct SFastBoxColiTri
{
    REF m_rGeom;
    V3 m_vTriNorm;
    M33 m_mTri;
    V3 m_avVerts[3];
    V3 m_avEdgePerps[3];
};

class ZFastBoxColi1
{
public:
    ZFastBoxColi1(ZTreeGroup* pGroup, float fExtraSpace, int lGeomConMask, bool bIgnoreNoHeroObjs);
    ZFastBoxColi1(ZTreeGroup* pGroup, float* vCen, float* m, float* vSize,
        float fExtraSpace, int lGeomConMask, V3p vDir, bool bIgnoreNoHeroObjs);
    ~ZFastBoxColi1();
    void SetBox(float* vCen, float* m, float* vSize, bool bRefresh);
    bool ChkLineColi(float* vStart, float* vLine, bool bTwoSided);
    void Update();
    void EnableExtendedMode(bool enable) { m_bExtendedMode = enable; }
    void EnableGates(bool enable) { m_bEnableGates = enable; }
    void IgnoreMovingObjects(bool enable) { m_bIgnoreMovingObjects = enable; }

    SFastBoxColiTri* m_pHitTri;
    float m_fHitTime;
    V3 m_vHitPos;
    REFTAB* m_pFaceList;

protected:
    void GetFaces();
    void AddFace(ZBaseGeom* pBaseGeom, const float* pVert0, const float* pVert1, const float* pVert2);
    bool AddFace(SFastBoxColiTri* pTri, ZBaseGeom* pBaseGeom,
        const float* pVert0, const float* pVert1, const float* pVert2);
    bool m_bBoxSet;
    ZTreeGroup* m_pTreeGroup;
    V3 m_vCen;
    M33 m_m;
    V3 m_vSize;
    bool m_bUseDir;
    V3 m_vDir;
    float m_fExtraSpace;
    int m_lGeomConMask;
    bool m_bExtendedMode;
    bool m_bEnableGates;
    bool m_bIgnoreMovingObjects;
    bool m_bIgnoreNoHeroObjs;
    unsigned int m_lMode;
    unsigned int m_lCurStrip;
    unsigned int m_lCurTri;
    float* m_pStripVertices;
    unsigned int m_lNrTris;
    ZBaseGeom* m_pBaseGeom;
    bool m_bMoveOn;
    SFastBoxColiTri* m_pTris;
    unsigned int m_lNrTrisInAll;

private:
    // Reconstruction helper shared by the two protected overloads.
    bool SkipFace(const float* n, ZBaseGeom* pBaseGeom) const;
};
#pragma pack(pop)

// Shared coordinate test. The fast box accepts segment endpoints, dynamics excludes them.
static inline bool InsideTriangle(const float* vStartLocal, const float* mInv)
{
    float a = vStartLocal[0] * mInv[0] + vStartLocal[1] * mInv[3] + vStartLocal[2] * mInv[6];
    if (a < 0.0f || a > 1.0f)
        return false;
    float b = vStartLocal[0] * mInv[1] + vStartLocal[1] * mInv[4] + vStartLocal[2] * mInv[7];
    if (b < 0.0f || a + b > 1.0f)
        return false;
    return true;
}

#endif
