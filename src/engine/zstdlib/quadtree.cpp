#include <math.h>
#include "quadtree.h"
#include "engine/system/uprintf.h"
#include "treecommon_inline.h"
#include "linebox_inline.h"
#include "engine/system/module_new.h"
#include "zmath_types.h"

void CNodeQuad::Init(CMemPool* pPool, CNodeQuad* pParent)
{
    if (!pParent)
        m_iParent = 0;
    else
        m_iParent = static_cast<unsigned short>(pPool->GetBlockNumFromPtr(pParent));
    if (pParent)
        m_iDepth = pParent->m_iDepth + 1;
    else
        m_iDepth = 0;
    m_tObjectList.Init();
    m_aiChildren[0] = 0;
    m_aiChildren[1] = 0;
    m_aiChildren[2] = 0;
    m_aiChildren[3] = 0;
}

bool CNodeQuad::IsLeaf()
{
    for (unsigned int iNode = 0; iNode < 4; ++iNode)
        if (ChildExists(iNode))
            return false;
    return true;
}

void CNodeQuad::Attach(CQuadtreeObj* pObject)
{
    m_tObjectList.Attach(pObject);
    pObject->m_pNode = this;
}

void CNodeQuad::Detach(CQuadtreeObj* pObject)
{
    m_tObjectList.Detach(pObject);
}

inline void CNodeQuad::Prune(CMemPool* pPool, bool recursive)
{
    CNodeQuad* pParent = GetParentPtr(pPool);
    for (unsigned int iNode = 0; iNode < 4; ++iNode)
    {
        if (pParent->GetChildPtr(pPool, iNode) == this)
        {
            pParent->SetChild(iNode, 0);
            if (recursive)
                pParent->DeleteEmpty(pPool);
            pPool->DeAlloc(this);
            return;
        }
    }
}

void CNodeQuad::DeleteEmpty(CMemPool* pPool)
{
    if (m_iParent && IsEmpty())
        Prune(pPool, true);
}

void CNodeQuad::DeleteEmptySingle(CMemPool* pPool)
{
    if (m_iParent && IsEmpty())
        Prune(pPool, false);
}

void CNodeQuad::Add(SRecurseAdd* pInfo)
{
    if (pInfo->iCurDepth == pInfo->iWantedDepth)
    {
        Attach(pInfo->pObject);
        return;
    }
    ++pInfo->iCurDepth;
    int iMask = ~((65536 >> pInfo->iCurDepth) - 1);
    int iNode = ((pInfo->iX & iMask) ? 1 : 0) | ((pInfo->iZ & iMask) ? 2 : 0);
    pInfo->iX &= ~iMask;
    pInfo->iZ &= ~iMask;
    if (!ChildExists(iNode))
    {
        if (pInfo->pPool->IsFull())
        {
            REH2_UPRINTF_ONCE(
                "WARNING: Quadtree. Not enough nodes available - object will be placed at non-optimal depth!");
            Attach(pInfo->pObject);
            return;
        }
        int iBlock;
        CNodeQuad* pChild = static_cast<CNodeQuad*>(pInfo->pPool->Alloc(iBlock));
        SetChild(iNode, iBlock);
        pChild->Init(pInfo->pPool, this);
    }
    GetChildPtr(pInfo->pPool, iNode)->Add(pInfo);
}

void CNodeQuad::CheckCube(SRecurseInfoCompiled* pInfo, CMemPool* pPool,
    int iDepth, int iNodeCenterX, int iNodeCenterZ)
{
    ++iDepth;
    int iSize = 65536 >> iDepth;
    for (CTreeObject* pObject = m_tObjectList.GetHead(); pObject; pObject = pObject->m_pNext)
    {
        if (CObjectInfo_IsOverlapAABB(&pObject->m_tInfo, pInfo->iMinX, pInfo->iMinY, pInfo->iMinZ,
            pInfo->iMaxX, pInfo->iMaxY, pInfo->iMaxZ))
            pInfo->pChkFunc(pObject->m_tInfo.iID, pInfo);
    }
    int iHalf = iSize >> 1;
    for (unsigned int iNode = 0; iNode < 4; ++iNode)
    {
        if (ChildExists(iNode))
        {
            int iCurCenterX = iNodeCenterX + TreeChildOffset(iHalf, iNode & 1);
            int iCurCenterZ = iNodeCenterZ + TreeChildOffset(iHalf, iNode & 2);
            if (pInfo->iMinX < iCurCenterX + iSize && pInfo->iMaxX >= iCurCenterX - iSize &&
                pInfo->iMinZ < iCurCenterZ + iSize && pInfo->iMaxZ >= iCurCenterZ - iSize)
            {
                if (pInfo->iMinX <= iCurCenterX - iSize && pInfo->iMaxX >= iCurCenterX + iSize &&
                    pInfo->iMinZ <= iCurCenterZ - iSize && pInfo->iMaxZ >= iCurCenterZ + iSize)
                    GetChildPtr(pPool, iNode)->GetObjects(pInfo, pPool);
                else
                    GetChildPtr(pPool, iNode)->CheckCube(pInfo, pPool, iDepth, iCurCenterX, iCurCenterZ);
            }
        }
    }
}

void CNodeQuad::GetObjects(SRecurseInfoCompiled* pInfo, CMemPool* pPool)
{
    for (CTreeObject* pObject = m_tObjectList.GetHead(); pObject; pObject = pObject->m_pNext)
        pInfo->pChkFunc(pObject->m_tInfo.iID, pInfo);
    for (unsigned int iNode = 0; iNode < 4; ++iNode)
    {
        if (ChildExists(iNode))
            GetChildPtr(pPool, iNode)->GetObjects(pInfo, pPool);
    }
}

inline bool __fastcall LineBoxFrontFacing(float fHalfDim, float fCenX, float fCenY,
    float fLinePosX, float fLinePosY, float fLineVecX, float fLineVecY,
    float* pXres, float* pYres, float* pT)
{
    float fTx = -1.0f;
    float fTy = -1.0f;
    TreeEnterAxis(fTx, fHalfDim, fCenX, fLinePosX, fLineVecX);
    TreeEnterAxis(fTy, fHalfDim, fCenY, fLinePosY, fLineVecY);
    float fT, fXres, fYres;
    if (fTx >= fTy)
    {
        fT = fTx;
        fYres = fT * fLineVecY + fLinePosY;
        if (fCenY - fHalfDim > fYres || fYres > fCenY + fHalfDim)
            return false;
        fXres = fT * fLineVecX + fLinePosX;
    }
    else
    {
        fT = fTy;
        fXres = fT * fLineVecX + fLinePosX;
        if (fCenX - fHalfDim > fXres || fXres > fCenX + fHalfDim)
            return false;
        fYres = fT * fLineVecY + fLinePosY;
    }
    *pXres = fXres;
    *pYres = fYres;
    *pT = fT;
    return fT >= 0.0f && fT <= 1.0f;
}

inline bool __fastcall LineBoxBackFacing(float fHalfDim, float fCenX, float fCenY,
    float fLinePosX, float fLinePosY, float fLineVecX, float fLineVecY, float* pT, int* pAxis)
{
    float fTx = 2.0f;
    float fTy = 2.0f;
    TreeExitAxis(fTx, fHalfDim, fCenX, fLinePosX, fLineVecX);
    TreeExitAxis(fTy, fHalfDim, fCenY, fLinePosY, fLineVecY);
    float fT;
    if (fTx <= fTy)
    {
        fT = fTx;
        *pAxis = 1;
    }
    else
    {
        fT = fTy;
        *pAxis = 2;
    }
    *pT = fT;
    return fT >= 0.0f && fT <= 1.0f;
}

bool CNodeQuad::CheckLinesegment2(SRecurseInfoCompiled* pInfo,
    CMemPool* pPool, int iNodeDim, int iCenX, int iCenZ)
{
    float fLineVecX = pInfo->pB[0] - pInfo->pA[0];
    float fLineVecY = pInfo->pB[1] - pInfo->pA[1];
    float fLineVecZ = pInfo->pB[2] - pInfo->pA[2];
    bool bHit = false;
    CTreeObject* pObject = m_tObjectList.GetHead();
    while (pObject)
    {
        float fT = -1.0f;
        bool bRes = LineVS_AABB(pObject->m_tInfo.iMinX, pObject->m_tInfo.iMinY, pObject->m_tInfo.iMinZ,
                pObject->m_tInfo.iMaxX, pObject->m_tInfo.iMaxY, pObject->m_tInfo.iMaxZ,
                pInfo->pA[0], pInfo->pA[1], pInfo->pA[2], fLineVecX, fLineVecY, fLineVecZ, &fT);
        if (bRes && pInfo->fResT > fT)
            bHit |= pInfo->pChkFunc(pObject->m_tInfo.iID, pInfo);
        pObject = pObject->m_pNext;
    }

    SlocSubNode sMyNodes[4];
    int i;
    int iNumNodesToProcess = 0;
    for (i = 0; i < 4u; ++i)
    {
        int x = i & 1;
        int z = (i >> 1) & 1;
        if (ChildExists(i))
        {
            CNodeQuad* child = GetChildPtr(pPool, i);
            int iHalfDim = iNodeDim >> 1;
            int iCx = TreeChildCenter(iCenX, iNodeDim, x);
            int iCz = TreeChildCenter(iCenZ, iNodeDim, z);
            float fT = -1.0f;
            bool bRes = LineVS_AABB(iCx - iHalfDim, 0.0f, iCz - iHalfDim,
                    iCx + iHalfDim, 65535.0f, iCz + iHalfDim,
                    pInfo->pA[0], pInfo->pA[1], pInfo->pA[2], fLineVecX, fLineVecY, fLineVecZ, &fT);
            if (bRes)
                QueueTreeChild(sMyNodes, iNumNodesToProcess, fT, i, child);
        }
    }
    i = 0;
    bool bDone = false;
    for (; i < iNumNodesToProcess && !bDone; ++i)
    {
        SlocSubNode node = ExtractMin(sMyNodes, iNumNodesToProcess - i);
        if (pInfo->fResT > node.fT)
        {
            unsigned char uVal = node.uBits;
            int iCx = TreeChildCenter(iCenX, iNodeDim, uVal & 1);
            int iCz = TreeChildCenter(iCenZ, iNodeDim, uVal & 2);
            bHit |= static_cast<CNodeQuad*>(node.pNode)->CheckLinesegment2(pInfo, pPool, iNodeDim >> 1, iCx, iCz);
        }
        else
        {
            bDone = true;
        }
    }
    return bHit;
}

CQuadtree::CQuadtree(int nMaxNodes)
{
    m_iObjects = 0;
    m_tPool.Init(sizeof(CNodeQuad), nMaxNodes, 1);
    m_pRoot = static_cast<CNodeQuad*>(m_tPool.Alloc());
    m_pRoot->Init(&m_tPool, 0);
    vset(m_vOrigin, 0.0f, 0.0f, 0.0f);
    m_fScale = 0.125f;
}

CQuadtree::~CQuadtree()
{
    m_tPool.DeInit();
}

void CQuadtree::SetOrigin(float* vOrigin)
{
    vcpy(m_vOrigin, vOrigin);
}

void CQuadtree::GetOrigin(float* vOrigin)
{
    vcpy(vOrigin, m_vOrigin);
}

void CQuadtree::SetScale(float fScale)
{
    m_fScale = fScale;
}

inline float CQuadtree::GetScale()
{
    return m_fScale;
}

void CQuadtree::Detach(CQuadtreeObj* pObject)
{
    pObject->m_pNode->Detach(pObject);
}

CQuadtreeObj* CQuadtree::CreateObject(int iID)
{
    return new CQuadtreeObj(iID);
}

// VC6 changes the movement checks if the three sizes pass through a
// function. Use only side-effect-free arguments.
#define REH2_TREE_MAX_DIMENSION(x, y, z) \
    ((x) > (y) ? ((x) > (z) ? (x) : (z)) : ((y) > (z) ? (y) : (z)))

int CQuadtree::GetEdgeLen(int iDepth)
{
    return 131072 / (1 << iDepth);
}

int CQuadtree::RMax(int iDepth)
{
    return GetEdgeLen(iDepth) / 4;
}

int CQuadtree::GetDepth(int iDimension)
{
    return iDimension > 1 ? 15 - Log2(iDimension) : 15;
}

int CQuadtree::GetNodeIndex(int iCenter, int iDepth)
{
    return static_cast<int>(floor((iCenter + 32768.0) / (65536 / (1 << iDepth))));
}

CQuadtreeObj* CQuadtree::AddMinMax(int iMinX, int iMinY, int iMinZ,
    int iMaxX, int iMaxY, int iMaxZ, unsigned int iID)
{
    // Any out-of-range component moves all three upper bounds to 65535.
    if (iMinX < 0 || iMinX >= 65536 || iMaxX < 0 || iMaxX >= 65536 ||
        iMinY < 0 || iMinY >= 65536 || iMaxY < 0 || iMaxY >= 65536 ||
        iMinZ < 0 || iMinZ >= 65536 || iMaxZ < 0 || iMaxZ >= 65536)
    {
        iMinX += 65535 - iMaxX;
        iMaxX = 65535;
        iMinY += 65535 - iMaxY;
        iMaxY = 65535;
        iMinZ += 65535 - iMaxZ;
        iMaxZ = 65535;
    }
    int iSizeX = iMaxX - iMinX + 1;
    int iSizeY = iMaxY - iMinY + 1;
    int iSizeZ = iMaxZ - iMinZ + 1;
    int iCenterX = iMinX + (iSizeX >> 1);
    int iCenterY = iMinY + (iSizeY >> 1);
    int iCenterZ = iMinZ + (iSizeZ >> 1);
    int iMaxDim = REH2_TREE_MAX_DIMENSION(iSizeX, iSizeY, iSizeZ);
    int iDepth = GetDepth(iMaxDim);
    CQuadtreeObj* pObject = CreateObject(iID);
    pObject->m_tInfo.iMinX = static_cast<unsigned short>(iMinX);
    pObject->m_tInfo.iMinY = static_cast<unsigned short>(iMinY);
    pObject->m_tInfo.iMinZ = static_cast<unsigned short>(iMinZ);
    pObject->m_tInfo.iMaxX = static_cast<unsigned short>(iMaxX);
    pObject->m_tInfo.iMaxY = static_cast<unsigned short>(iMaxY);
    pObject->m_tInfo.iMaxZ = static_cast<unsigned short>(iMaxZ);
    SRecurseAdd tInfo;
    tInfo.pPool = &m_tPool;
    tInfo.pObject = pObject;
    tInfo.iWantedDepth = iDepth;
    tInfo.iX = iCenterX;
    tInfo.iY = iCenterY;
    tInfo.iZ = iCenterZ;
    tInfo.iCurDepth = 0;
    m_pRoot->Add(&tInfo);
    ++m_iObjects;
    return pObject;
}

inline void CQuadtree::InsertAt(CQuadtreeObj* pObject, int x, int z, int size)
{
    int iDepth = GetDepth(size);
    SRecurseAdd tInfo;
    tInfo.pPool = &m_tPool;
    tInfo.pObject = pObject;
    tInfo.iWantedDepth = iDepth;
    tInfo.iX = x;
    tInfo.iY = 0;
    tInfo.iZ = z;
    tInfo.iCurDepth = 0;
    m_pRoot->Add(&tInfo);
}

inline void CQuadtree::Reinsert(CQuadtreeObj* pObject, int x, int z, int iSizeX, int iSizeY, int iSizeZ)
{
    Detach(pObject);
    pObject->m_pNode->DeleteEmpty(&m_tPool);
    int iMaxDim = REH2_TREE_MAX_DIMENSION(iSizeX, iSizeY, iSizeZ);
    InsertAt(pObject, x, z, iMaxDim);
}

inline void CQuadtree::Reinsert(CQuadtreeObj* pObject, int x, int z, int size)
{
    Detach(pObject);
    pObject->m_pNode->DeleteEmpty(&m_tPool);
    InsertAt(pObject, x, z, size);
}

// Keep the sibling transfer in both callers. A separate child lookup makes
// VC6 stop inlining CNodeQuad::Prune in the min/max Move overload.
#define REH2_ATTACH_SIBLING(OBJECT, PARENT, SIZE, X, Z) \
    do { \
        int iNode = (((X) & (SIZE)) ? 1 : 0) + (((Z) & (SIZE)) ? 2 : 0); \
        Detach((OBJECT)); \
        (OBJECT)->m_pNode->DeleteEmptySingle(&m_tPool); \
        CNodeQuad* pInsertNode; \
        if ((PARENT)->ChildExists(iNode)) \
            pInsertNode = (PARENT)->GetChildPtr(&m_tPool, iNode); \
        else \
        { \
            int iBlock; \
            pInsertNode = static_cast<CNodeQuad*>(m_tPool.Alloc(iBlock)); \
            (PARENT)->SetChild(iNode, iBlock); \
            pInsertNode->Init(&m_tPool, (PARENT)); \
        } \
        pInsertNode->Attach((OBJECT)); \
    } while (0)

inline void CQuadtree::Move(CQuadtreeObj* pObject, int iNewX, int iNewY, int iNewZ)
{
    int iSizeX = pObject->m_tInfo.iMaxX - pObject->m_tInfo.iMinX + 1;
    int iSizeY = pObject->m_tInfo.iMaxY - pObject->m_tInfo.iMinY + 1;
    int iSizeZ = pObject->m_tInfo.iMaxZ - pObject->m_tInfo.iMinZ + 1;
    if (iNewX - (iSizeX >> 1) < 0 || iNewX + (iSizeX >> 1) >= 65536 ||
        iNewY - (iSizeY >> 1) < 0 || iNewY + (iSizeY >> 1) >= 65536 ||
        iNewZ - (iSizeZ >> 1) < 0 || iNewZ + (iSizeZ >> 1) >= 65536)
    {
        if (iNewX - (iSizeX >> 1) < 0) iNewX = iSizeX >> 1;
        else if (iNewX + (iSizeX >> 1) >= 65536) iNewX = 65535 - (iSizeX >> 1);
        if (iNewY - (iSizeY >> 1) < 0) iNewY = iSizeY >> 1;
        else if (iNewY + (iSizeY >> 1) >= 65536) iNewY = 65535 - (iSizeY >> 1);
        if (iNewZ - (iSizeZ >> 1) < 0) iNewZ = iSizeZ >> 1;
        else if (iNewZ + (iSizeZ >> 1) >= 65536) iNewZ = 65535 - (iSizeZ >> 1);
    }
    int iCenterX = pObject->m_tInfo.iMinX + (iSizeX >> 1);
    int iCenterZ = pObject->m_tInfo.iMinZ + (iSizeZ >> 1);
    int iStrictSize = 65536 >> pObject->m_pNode->GetDepth();
    pObject->m_tInfo.iMinX = static_cast<unsigned short>(iNewX - (iSizeX >> 1));
    pObject->m_tInfo.iMinY = static_cast<unsigned short>(iNewY - (iSizeY >> 1));
    pObject->m_tInfo.iMinZ = static_cast<unsigned short>(iNewZ - (iSizeZ >> 1));
    pObject->m_tInfo.iMaxX = static_cast<unsigned short>(pObject->m_tInfo.iMinX + iSizeX - 1);
    pObject->m_tInfo.iMaxY = static_cast<unsigned short>(pObject->m_tInfo.iMinY + iSizeY - 1);
    pObject->m_tInfo.iMaxZ = static_cast<unsigned short>(pObject->m_tInfo.iMinZ + iSizeZ - 1);
    int iNodeLowX = iCenterX & ~(iStrictSize - 1);
    int iNodeLowZ = iCenterZ & ~(iStrictSize - 1);
    if (iNewX >= iNodeLowX && iNewX < iNodeLowX + iStrictSize &&
        iNewZ >= iNodeLowZ && iNewZ < iNodeLowZ + iStrictSize)
        return;
    CNodeQuad* pParent = pObject->m_pNode->GetParentPtr(&m_tPool);
    int iParentStrictSize = iStrictSize << 1;
    iNodeLowX = iCenterX & ~(iParentStrictSize - 1);
    iNodeLowZ = iCenterZ & ~(iParentStrictSize - 1);
    if (iNewX >= iNodeLowX && iNewX < iNodeLowX + iParentStrictSize &&
        iNewZ >= iNodeLowZ && iNewZ < iNodeLowZ + iParentStrictSize)
    {
        REH2_ATTACH_SIBLING(pObject, pParent, iStrictSize, iNewX, iNewZ);
        return;
    }
    Reinsert(pObject, iNewX, iNewZ, iSizeX, iSizeY, iSizeZ);
}

void CQuadtree::Move(CQuadtreeObj* pObject, LV3p pMin, LV3p pMax)
{
    if (pMin[0] < 0) pMin[0] = 0;
    if (pMin[1] < 0) pMin[1] = 0;
    if (pMin[2] < 0) pMin[2] = 0;
    if (pMax[0] >= 65536) pMax[0] = 65535;
    if (pMax[1] >= 65536) pMax[1] = 65535;
    if (pMax[2] >= 65536) pMax[2] = 65535;

    LV3 vNewSize;
    vNewSize[0] = pMax[0] - pMin[0] + 1;
    vNewSize[1] = pMax[1] - pMin[1] + 1;
    vNewSize[2] = pMax[2] - pMin[2] + 1;
    LV3 vCurSize;
    vCurSize[0] = pObject->m_tInfo.iMaxX - pObject->m_tInfo.iMinX + 1;
    vCurSize[2] = pObject->m_tInfo.iMaxZ - pObject->m_tInfo.iMinZ + 1;
    LV3 vCurCenter;
    vCurCenter[0] = pObject->m_tInfo.iMinX + (vCurSize[0] >> 1);
    vCurCenter[2] = pObject->m_tInfo.iMinZ + (vCurSize[2] >> 1);

    pObject->m_tInfo.iMinX = static_cast<unsigned short>(pMin[0]);
    pObject->m_tInfo.iMinY = static_cast<unsigned short>(pMin[1]);
    pObject->m_tInfo.iMinZ = static_cast<unsigned short>(pMin[2]);
    pObject->m_tInfo.iMaxX = static_cast<unsigned short>(pMax[0]);
    pObject->m_tInfo.iMaxY = static_cast<unsigned short>(pMax[1]);
    pObject->m_tInfo.iMaxZ = static_cast<unsigned short>(pMax[2]);
    int iNewMaxSize = REH2_TREE_MAX_DIMENSION(vNewSize[0], vNewSize[1], vNewSize[2]);
    LV3 vNew;
    vNew[0] = pObject->m_tInfo.iMinX + (vNewSize[0] >> 1);
    vNew[2] = pObject->m_tInfo.iMinZ + (vNewSize[2] >> 1);

    int iStrictSize = 65536 >> pObject->m_pNode->GetDepth();
    if (iNewMaxSize <= iStrictSize && iNewMaxSize >= (iStrictSize >> 1))
    {
        int iNodeLowX = vCurCenter[0] & ~(iStrictSize - 1);
        int iNodeLowZ = vCurCenter[2] & ~(iStrictSize - 1);
        if (vNew[0] >= iNodeLowX && vNew[0] < iNodeLowX + iStrictSize &&
            vNew[2] >= iNodeLowZ && vNew[2] < iNodeLowZ + iStrictSize)
            return;
        CNodeQuad* pParent = pObject->m_pNode->GetParentPtr(&m_tPool);
        int iParentStrictSize = iStrictSize << 1;
        iNodeLowX = vCurCenter[0] & ~(iParentStrictSize - 1);
        iNodeLowZ = vCurCenter[2] & ~(iParentStrictSize - 1);
        if (vNew[0] >= iNodeLowX && vNew[0] < iNodeLowX + iParentStrictSize &&
            vNew[2] >= iNodeLowZ && vNew[2] < iNodeLowZ + iParentStrictSize)
        {
            REH2_ATTACH_SIBLING(pObject, pParent, iStrictSize, vNew[0], vNew[2]);
            return;
        }
        Reinsert(pObject, vNew[0], vNew[2], iNewMaxSize);
    }
    else
        Reinsert(pObject, vNew[0], vNew[2], iNewMaxSize);
}

#undef REH2_ATTACH_SIBLING

void CQuadtree::Delete(CQuadtreeObj* pObject)
{
    Detach(pObject);
    --m_iObjects;
    pObject->m_pNode->DeleteEmpty(&m_tPool);
    delete pObject;
}

void CQuadtree::CheckCube(SRecurseInfoCompiled* pInfo,
    int iMinX, int iMinY, int iMinZ, int iMaxX, int iMaxY, int iMaxZ)
{
    pInfo->iMinX = iMinX - 1;
    pInfo->iMinY = iMinY - 1;
    pInfo->iMinZ = iMinZ - 1;
    pInfo->iMaxX = iMaxX + 1;
    pInfo->iMaxY = iMaxY + 1;
    pInfo->iMaxZ = iMaxZ + 1;
    m_pRoot->CheckCube(pInfo, &m_tPool, 0, 32768, 32768);
}

void CQuadtree::CheckCube(SRecurseInfoCompiled* pInfo, V3p pMin, V3p pMax)
{
    LV3 vMin;
    LV3 vMax;
    REH2_CONVERT_TREE_BOUNDS(vMin, vMax, pMin, pMax);
    CheckCube(pInfo, vMin[0], vMin[1], vMin[2], vMax[0], vMax[1], vMax[2]);
}

CQuadtreeObj* CQuadtree::AddMinMax(V3p pMin, V3p pMax, unsigned int iID)
{
    LV3 vMin;
    LV3 vMax;
    REH2_CONVERT_TREE_BOUNDS(vMin, vMax, pMin, pMax);
    return AddMinMax(vMin[0], vMin[1], vMin[2], vMax[0], vMax[1], vMax[2], iID);
}

inline void CQuadtree::Move(CQuadtreeObj* pObject, V3p pPos)
{
    LV3 vPos;
    ConvToOCS(vPos, pPos);
    Move(pObject, vPos[0], vPos[1], vPos[2]);
}

void CQuadtree::Move(CQuadtreeObj* pObject, V3p pMin, V3p pMax)
{
    LV3 vMin;
    LV3 vMax;
    REH2_CONVERT_TREE_BOUNDS(vMin, vMax, pMin, pMax);
    Move(pObject, vMin, vMax);
}

bool CQuadtree::CheckLinesegment2(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB)
{
    V3 tA = REH2_TREE_ENDPOINT(pA);
    V3 tB = REH2_TREE_ENDPOINT(pB);
    pInfo->pA = tA;
    pInfo->pB = tB;
    return m_pRoot->CheckLinesegment2(pInfo, &m_tPool, 65536, 32768, 32768);
}

bool CQuadtree::CheckLinesegment(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB)
{
    return CheckLinesegment2(pInfo, pA, pB);
}

void CQuadtree::GetEverything(SRecurseInfoCompiled* pInfo)
{
    m_pRoot->GetObjects(pInfo, &m_tPool);
}
