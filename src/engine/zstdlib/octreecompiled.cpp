#ifdef REH2_RENDER_D3D
#include "engine/system/module_delete.h"
#endif
#include "octreecompiled.h"
#include "treecommon_inline.h"
#include "zmath_types.h"

inline ZNodeCompiled* ZNodeCompiled::GetFirstChildPtr(const void* base)
{
    if (!m_iFirstChild)
        return 0;
    return static_cast<ZNodeCompiled*>(const_cast<void*>(base)) + m_iFirstChild;
}

inline ZNodeCompiled* ZNodeCompiled::GetChildPtr(const void* pxBasePtrNodes, int iNode)
{
    if (m_iFirstChild)
    {
        ZNodeCompiled* pChild = static_cast<ZNodeCompiled*>(const_cast<void*>(pxBasePtrNodes)) + m_iFirstChild;
        int last;
        do
        {
            int nID = pChild->GetNodeID();
            if (nID == iNode)
                return pChild;
            if (nID > iNode)
                return 0;
            last = pChild->IsLast();
            ++pChild;
        } while (!last);
    }
    return 0;
}

void ZNodeCompiled::RemapObjects(SRecurseInfoRemap* pInfo)
{
    int iNumObjects = GetNumObjects();
    if (iNumObjects > 0)
    {
        CObjectInfo* pObject = GetFirstObjectPtr(pInfo->pxBasePtrObjects);
        for (int iObject = 0; iObject < iNumObjects; ++iObject, ++pObject)
        {
            pObject->iID = pInfo->pfRemap(pObject->iID);
        }
    }
    ZNodeCompiled* pChild = GetFirstChildPtr(pInfo->pxBasePtrNodes);
    if (pChild)
    {
        int last;
        do
        {
            pChild->RemapObjects(pInfo);
            last = pChild->IsLast();
            ++pChild;
        } while (!last);
    }
}

void ZNodeCompiled::CheckCube(SRecurseInfoCompiled* pInfo, int iDepth, int iNodeCenterX, int iNodeCenterY, int iNodeCenterZ)
{
    ++iDepth;
    int iSize = 65536 >> iDepth;
    int iNumObjects = GetNumObjects();
    if (iNumObjects > 0)
    {
        CObjectInfo* pObject = GetFirstObjectPtr(pInfo->pxBasePtrObjects);
        for (int iObject = 0; iObject < iNumObjects; ++iObject, ++pObject)
        {
            if (CObjectInfo_IsOverlapAABB(pObject, pInfo->iMinX, pInfo->iMinY, pInfo->iMinZ,
                pInfo->iMaxX, pInfo->iMaxY, pInfo->iMaxZ))
            {
                pInfo->pChkFunc(pObject->iID, pInfo);
            }
        }
    }
    ZNodeCompiled* pChild = GetFirstChildPtr(pInfo->pxBasePtrNodes);
    if (pChild)
    {
        int iHalf = iSize >> 1;
        int last;
        do
        {
            int octant = pChild->GetNodeID();
            int iCurCenterX = iNodeCenterX + TreeChildOffset(iHalf, octant & 1);
            int iCurCenterY = iNodeCenterY + TreeChildOffset(iHalf, octant & 2);
            int iCurCenterZ = iNodeCenterZ + TreeChildOffset(iHalf, octant & 4);
            if (pInfo->iMinX < iCurCenterX + iSize && pInfo->iMaxX >= iCurCenterX - iSize &&
                pInfo->iMinY < iCurCenterY + iSize && pInfo->iMaxY >= iCurCenterY - iSize &&
                pInfo->iMinZ < iCurCenterZ + iSize && pInfo->iMaxZ >= iCurCenterZ - iSize)
            {
                if (pInfo->iMinX <= iCurCenterX - iSize && pInfo->iMaxX >= iCurCenterX + iSize &&
                    pInfo->iMinY <= iCurCenterY - iSize && pInfo->iMaxY >= iCurCenterY + iSize &&
                    pInfo->iMinZ <= iCurCenterZ - iSize && pInfo->iMaxZ >= iCurCenterZ + iSize)
                {
                    pChild->GetObjects(pInfo);
                }
                else
                {
                    pChild->CheckCube(pInfo, iDepth, iCurCenterX, iCurCenterY, iCurCenterZ);
                }
            }
            last = pChild->IsLast();
            ++pChild;
        } while (!last);
    }
}

void ZNodeCompiled::GetObjects(SRecurseInfoCompiled* pInfo)
{
    int iNumObjects = GetNumObjects();
    if (iNumObjects > 0)
    {
        CObjectInfo* pObject = GetFirstObjectPtr(pInfo->pxBasePtrObjects);
        for (int iObject = 0; iObject < iNumObjects; ++iObject, ++pObject)
        {
            pInfo->pChkFunc(pObject->iID, pInfo);
        }
    }
    ZNodeCompiled* pChild = GetFirstChildPtr(pInfo->pxBasePtrNodes);
    if (pChild)
    {
        int last;
        do
        {
            pChild->GetObjects(pInfo);
            last = pChild->IsLast();
            ++pChild;
        } while (!last);
    }
}

bool ZNodeCompiled::CheckLinesegment2(SRecurseInfoCompiled* pInfo, int iNodeDim,
    int iCenX, int iCenY, int iCenZ)
{
    float fLineVecX = pInfo->pB[0] - pInfo->pA[0];
    float fLineVecY = pInfo->pB[1] - pInfo->pA[1];
    float fLineVecZ = pInfo->pB[2] - pInfo->pA[2];
    bool bHit = false;
    int iNumObjects = GetNumObjects();
    if (iNumObjects > 0)
    {
        CObjectInfo* pObject = GetFirstObjectPtr(pInfo->pxBasePtrObjects);
        for (int iObject = 0; iObject < iNumObjects; ++iObject, ++pObject)
        {
            float fT = -1.0f;
            bool bRes = LineVS_AABB(pObject->iMinX, pObject->iMinY, pObject->iMinZ,
                    pObject->iMaxX, pObject->iMaxY, pObject->iMaxZ,
                    pInfo->pA[0], pInfo->pA[1], pInfo->pA[2], fLineVecX, fLineVecY, fLineVecZ, &fT);
            if (bRes && pInfo->fResT > fT)
            {
                bHit |= pInfo->pChkFunc(pObject->iID, pInfo);
            }
        }
    }

    SlocSubNode sMyNodes[8];
    int i;
    int iNumNodesToProcess = 0;
    ZNodeCompiled* pChild = GetFirstChildPtr(pInfo->pxBasePtrNodes);
    if (pChild)
    {
        int iHalfDim = iNodeDim >> 1;
        int last;
        do
        {
            i = pChild->GetNodeID();
            int x = i & 1;
            int y = (i >> 1) & 1;
            int z = (i >> 2) & 1;
            int iCx = TreeChildCenter(iCenX, iNodeDim, x);
            int iCy = TreeChildCenter(iCenY, iNodeDim, y);
            int iCz = TreeChildCenter(iCenZ, iNodeDim, z);
            float fT = -1.0f;
            bool bRes = LineVS_AABB(iCx - iHalfDim, iCy - iHalfDim, iCz - iHalfDim,
                    iCx + iHalfDim, iCy + iHalfDim, iCz + iHalfDim,
                    pInfo->pA[0], pInfo->pA[1], pInfo->pA[2], fLineVecX, fLineVecY, fLineVecZ, &fT);
            if (bRes)
                QueueTreeChild(sMyNodes, iNumNodesToProcess, fT, i, pChild);
            last = pChild->IsLast();
            ++pChild;
        } while (!last);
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
            int iCy = TreeChildCenter(iCenY, iNodeDim, uVal & 2);
            int iCz = TreeChildCenter(iCenZ, iNodeDim, uVal & 4);
            bHit |= static_cast<ZNodeCompiled*>(node.pNode)->CheckLinesegment2(pInfo, iNodeDim >> 1, iCx, iCy, iCz);
        }
        else
        {
            bDone = true;
        }
    }
    return bHit;
}

void ZNodeCompiled::CheckPoint(SRecurseInfoCompiled* pInfo, int iNodeCenterX, int iNodeCenterY, int iNodeCenterZ)
{
    ++pInfo->iDepth;
    int iNumObjects = GetNumObjects();
    if (iNumObjects > 0)
    {
        CObjectInfo* pObject = GetFirstObjectPtr(pInfo->pxBasePtrObjects);
        for (int iObject = 0; iObject < iNumObjects; ++iObject, ++pObject)
        {
            if (pInfo->vPos[0] >= pObject->iMinX && pInfo->vPos[0] <= pObject->iMaxX &&
                pInfo->vPos[1] >= pObject->iMinY && pInfo->vPos[1] <= pObject->iMaxY &&
                pInfo->vPos[2] >= pObject->iMinZ && pInfo->vPos[2] <= pObject->iMaxZ)
            {
                pInfo->pChkFunc(pObject->iID, pInfo);
            }
        }
    }
    ZNodeCompiled* pChild = GetFirstChildPtr(pInfo->pxBasePtrNodes);
    if (pChild)
    {
        int iSize = 65536 >> pInfo->iDepth;
        int iHalf = iSize >> 1;
        int last;
        do
        {
            int octant = pChild->GetNodeID();
            int iCurCenterX = iNodeCenterX + TreeChildOffset(iHalf, octant & 1);
            int iCurCenterY = iNodeCenterY + TreeChildOffset(iHalf, octant & 2);
            int iCurCenterZ = iNodeCenterZ + TreeChildOffset(iHalf, octant & 4);
            if (pInfo->vPos[0] < iCurCenterX + iSize && pInfo->vPos[0] >= iCurCenterX - iSize &&
                pInfo->vPos[1] < iCurCenterY + iSize && pInfo->vPos[1] >= iCurCenterY - iSize &&
                pInfo->vPos[2] < iCurCenterZ + iSize && pInfo->vPos[2] >= iCurCenterZ - iSize)
            {
                pChild->CheckPoint(pInfo, iCurCenterX, iCurCenterY, iCurCenterZ);
            }
            last = pChild->IsLast();
            ++pChild;
        } while (!last);
    }
    --pInfo->iDepth;
}

void* ZOctreeCompiled::GetTreeDataPtr()
{
    return m_pxTree;
}

void ZOctreeCompiled::Init(void* pxTree)
{
    m_pxTree = pxTree;
    SCompiledTreeHeader* header = static_cast<SCompiledTreeHeader*>(pxTree);
    float fScale = header->fScale;
    SetScale(fScale);
    SetOrigin(header->vOrigin);
}

inline void* ZOctreeCompiled::GetBasePtrNodes()
{
    return static_cast<SCompiledTreeHeader*>(m_pxTree) + 1;
}

inline void* ZOctreeCompiled::GetBasePtrObjects()
{
    return static_cast<char*>(m_pxTree) + static_cast<SCompiledTreeHeader*>(m_pxTree)->iObjectOffset;
}

bool ZOctreeCompiled::CheckLinesegment(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB)
{
    return CheckLinesegment2(pInfo, pA, pB);
}

inline void ZOctreeCompiled::CheckCube(SRecurseInfoCompiled* pInfo,
    int iMinX, int iMinY, int iMinZ, int iMaxX, int iMaxY, int iMaxZ)
{
    pInfo->pxBasePtrNodes = GetBasePtrNodes();
    pInfo->pxBasePtrObjects = GetBasePtrObjects();
    pInfo->iMinX = iMinX;
    pInfo->iMinY = iMinY;
    pInfo->iMinZ = iMinZ;
    pInfo->iMaxX = iMaxX;
    pInfo->iMaxY = iMaxY;
    pInfo->iMaxZ = iMaxZ;
    static_cast<ZNodeCompiled*>(pInfo->pxBasePtrNodes)->CheckCube(pInfo, 0, 32768, 32768, 32768);
}

void ZOctreeCompiled::CheckCube(SRecurseInfoCompiled* pInfo, float* vMin, float* vMax)
{
    LV3 tMin;
    LV3 tMax;
    REH2_CONVERT_TREE_BOUNDS(tMin, tMax, vMin, vMax);
    CheckCube(pInfo, tMin[0], tMin[1], tMin[2], tMax[0], tMax[1], tMax[2]);
}

void ZOctreeCompiled::GetEverything(SRecurseInfoCompiled* pInfo)
{
    ZNodeCompiled* root = static_cast<ZNodeCompiled*>(pInfo->pxBasePtrNodes);
    root->GetObjects(pInfo);
}

// The unused first variant sets up the query but does not traverse it.
// As in CheckLinesegment2, the endpoint pointers expire on return.
inline bool ZOctreeCompiled::CheckLinesegment1(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB)
{
    V3 tA = REH2_TREE_ENDPOINT(pA);
    V3 tB = REH2_TREE_ENDPOINT(pB);
    pInfo->pxBasePtrNodes = GetBasePtrNodes();
    pInfo->pxBasePtrObjects = GetBasePtrObjects();
    pInfo->pA = tA;
    pInfo->pB = tB;
    return false;
}

bool ZOctreeCompiled::CheckLinesegment2(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB)
{
    V3 tA = REH2_TREE_ENDPOINT(pA);
    V3 tB = REH2_TREE_ENDPOINT(pB);
    pInfo->pxBasePtrNodes = GetBasePtrNodes();
    pInfo->pxBasePtrObjects = GetBasePtrObjects();
    pInfo->pA = tA;
    pInfo->pB = tB;
    return static_cast<ZNodeCompiled*>(pInfo->pxBasePtrNodes)->CheckLinesegment2(pInfo, 65536, 32768, 32768, 32768);
}

void ZOctreeCompiled::RemapObjects(ZOctreeCallback pfRemap)
{
    SRecurseInfoRemap tInfo;
    tInfo.pxBasePtrNodes = GetBasePtrNodes();
    tInfo.pxBasePtrObjects = GetBasePtrObjects();
    tInfo.pfRemap = pfRemap;

    static_cast<ZNodeCompiled*>(GetBasePtrNodes())->RemapObjects(&tInfo);
}

void ZOctreeCompiled::CheckPoint(SRecurseInfoCompiled* pInfo, const float* vPos)
{
    LV3p pOCS = pInfo->vPos;
    ConvToOCS_NoAssert(pOCS, vPos);
    pInfo->pxBasePtrNodes = GetBasePtrNodes();
    pInfo->pxBasePtrObjects = GetBasePtrObjects();
    pInfo->iDepth = 0;
    static_cast<ZNodeCompiled*>(GetBasePtrNodes())->CheckPoint(pInfo, 32768, 32768, 32768);
}
