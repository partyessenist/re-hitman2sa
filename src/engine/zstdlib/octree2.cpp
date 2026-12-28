#include "octree2.h"
#include "zmath_inline.h"
#include "linebox_inline.h"

void ZOctree::SetOrigin(float* vOrigin)
{
    vcpy(m_vOrigin, vOrigin);
}

void ZOctree::GetOrigin(V3p vOrigin)
{
    vcpy(vOrigin, m_vOrigin);
}

COctreeObj* ZOctree::AddMinMax(float* vMin, float* vMax, unsigned int iID, COctreeObj* pObject) { return 0; }
void ZOctree::Move(COctreeObj* pObject, float* vMin, float* vMax) {}
void ZOctree::Delete(COctreeObj* pObject, bool isKeep) {}
void* ZOctree::Compile(int& iTreeSize) { return 0; }

inline bool __fastcall LineBoxFrontFacing(float fHalfDim, float fCenX, float fCenY, float fCenZ,
    float fLinePosX, float fLinePosY, float fLinePosZ,
    float fLineVecX, float fLineVecY, float fLineVecZ,
    float* pXres, float* pYres, float* pZres, float* pT)
{
    float fTx = -1.0f;
    float fTy = -1.0f;
    float fTz = -1.0f;
    TreeEnterAxis(fTx, fHalfDim, fCenX, fLinePosX, fLineVecX);
    TreeEnterAxis(fTy, fHalfDim, fCenY, fLinePosY, fLineVecY);
    TreeEnterAxis(fTz, fHalfDim, fCenZ, fLinePosZ, fLineVecZ);
    // The Windows boundary tolerance is 1e-5. SLUS uses 1/8192.
    float fT, fXres, fYres, fZres;
    if (fTx >= fTy && fTx >= fTz)
    {
        fT = fTx;
        fYres = fT * fLineVecY + fLinePosY;
        fZres = fT * fLineVecZ + fLinePosZ;
        if (fCenY - fHalfDim - 1e-5f > fYres || fYres > fCenY + fHalfDim + 1e-5f ||
            fCenZ - fHalfDim - 1e-5f > fZres || fZres > fCenZ + fHalfDim + 1e-5f)
            return false;
        fXres = fT * fLineVecX + fLinePosX;
    }
    else if (fTy >= fTz)
    {
        fT = fTy;
        fZres = fT * fLineVecZ + fLinePosZ;
        fXres = fT * fLineVecX + fLinePosX;
        if (fCenZ - fHalfDim - 1e-5f > fZres || fZres > fCenZ + fHalfDim + 1e-5f ||
            fCenX - fHalfDim - 1e-5f > fXres || fXres > fCenX + fHalfDim + 1e-5f)
            return false;
        fYres = fT * fLineVecY + fLinePosY;
    }
    else
    {
        fT = fTz;
        fXres = fT * fLineVecX + fLinePosX;
        fYres = fT * fLineVecY + fLinePosY;
        if (fCenX - fHalfDim - 1e-5f > fXres || fXres > fCenX + fHalfDim + 1e-5f ||
            fCenY - fHalfDim - 1e-5f > fYres || fYres > fCenY + fHalfDim + 1e-5f)
            return false;
        fZres = fT * fLineVecZ + fLinePosZ;
    }
    *pXres = fXres;
    *pYres = fYres;
    *pZres = fZres;
    *pT = fT;
    return fT >= 0.0f && fT <= 1.0f;
}

inline bool __fastcall LineBoxBackFacing(float fHalfDim, float fCenX, float fCenY, float fCenZ,
    float fLinePosX, float fLinePosY, float fLinePosZ,
    float fLineVecX, float fLineVecY, float fLineVecZ, float* pT, int* pAxis)
{
    float fTx = 2.0f;
    float fTy = 2.0f;
    float fTz = 2.0f;
    TreeExitAxis(fTx, fHalfDim, fCenX, fLinePosX, fLineVecX);
    TreeExitAxis(fTy, fHalfDim, fCenY, fLinePosY, fLineVecY);
    TreeExitAxis(fTz, fHalfDim, fCenZ, fLinePosZ, fLineVecZ);
    float fT;
    if (fTx <= fTy && fTx <= fTz)
    {
        fT = fTx;
        *pAxis = 1;
    }
    else if (fTy <= fTz)
    {
        fT = fTy;
        *pAxis = 2;
    }
    else
    {
        fT = fTz;
        *pAxis = 3;
    }
    *pT = fT;
    return fT >= 0.0f && fT <= 1.0f;
}
