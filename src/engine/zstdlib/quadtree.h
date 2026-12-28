#ifndef REH2_QUADTREE_H
#define REH2_QUADTREE_H

#include "mempool.h"
#include "treecommon.h"

struct CQuadtreeObj : CTreeObject
{
    explicit CQuadtreeObj(int iID) : CTreeObject(iID) {}

    CNodeQuad* m_pNode;
};

struct SRecurseAdd
{
    CMemPool* pPool;
    CQuadtreeObj* pObject;
    int iCurDepth;
    int iWantedDepth;
    int iX, iY, iZ;
};

struct CNodeQuad
{
private:
    unsigned short m_iParent;
    unsigned short m_aiChildren[4];
    unsigned short m_iDepth;
    CTreeObjectList m_tObjectList;
    void Prune(CMemPool* pPool, bool recursive);

public:
    bool IsLeaf();
    bool IsEmpty() { return m_tObjectList.IsEmpty() && IsLeaf(); }
    void DeleteEmpty(CMemPool* pPool);
    void DeleteEmptySingle(CMemPool* pPool);
    void Attach(CQuadtreeObj* pObject);
    void Detach(CQuadtreeObj* pObject);
    void Add(SRecurseAdd* pInfo);
    void Init(CMemPool* pPool, CNodeQuad* pParent);
    void GetObjects(SRecurseInfoCompiled* pInfo, CMemPool* pPool);
    void CheckCube(SRecurseInfoCompiled* pInfo, CMemPool* pPool,
        int iDepth, int iNodeCenterX, int iNodeCenterZ);
    bool CheckLinesegment2(SRecurseInfoCompiled* pInfo, CMemPool* pPool,
        int iNodeDim, int iCenX, int iCenZ);

    CNodeQuad* GetParentPtr(CMemPool* pPool)
    {
        return static_cast<CNodeQuad*>(pPool->GetPtrFromBlockNum(m_iParent));
    }
    bool ChildExists(int iNode) { return m_aiChildren[iNode] != 0; }
    int GetDepth() { return m_iDepth; }
    void SetChild(int iNode, int iBlock) { m_aiChildren[iNode] = static_cast<unsigned short>(iBlock); }
    CNodeQuad* GetChildPtr(CMemPool* pPool, int iNode)
    {
        return static_cast<CNodeQuad*>(pPool->GetPtrFromBlockNum(m_aiChildren[iNode]));
    }
};

#pragma pack(push, 1)
class CQuadtree
{
public:
    explicit CQuadtree(int nMaxNodes);
    ~CQuadtree();
    CQuadtreeObj* AddMinMax(V3p pMin, V3p pMax, unsigned int iID);
    void Move(CQuadtreeObj* pObject, V3p pPos);
    void Move(CQuadtreeObj* pObject, V3p pMin, V3p pMax);
    void Delete(CQuadtreeObj* pObject);
    void SetOrigin(float* vOrigin);
    void GetOrigin(float* vOrigin);
    void SetScale(float fScale);
    float GetScale();
    CQuadtreeObj* CreateObject(int iID);
    void CheckCube(SRecurseInfoCompiled* pInfo, V3p pMin, V3p pMax);
    bool CheckLinesegment(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB);
    void GetEverything(SRecurseInfoCompiled* pInfo);

    int GetEdgeLen(int iDepth);
    int RMax(int iDepth);
    int GetDepth(int iDimension);
    int GetNodeIndex(int iCenter, int iDepth);
    int ConvToOCS(float value, float origin)
    {
        return TreeCell(value, origin, m_fScale);
    }
    void ConvToOCS(int* vPos, float* pPos)
    {
        ConvertTreePosition(*this, vPos, pPos, m_vOrigin);
    }

private:
    CQuadtreeObj* AddMinMax(int iMinX, int iMinY, int iMinZ,
        int iMaxX, int iMaxY, int iMaxZ, unsigned int iID);
    void Move(CQuadtreeObj* pObject, int iNewX, int iNewY, int iNewZ);
    void Move(CQuadtreeObj* pObject, LV3p pMin, LV3p pMax);
    void Detach(CQuadtreeObj* pObject);
    void InsertAt(CQuadtreeObj* pObject, int x, int z, int size);
    void Reinsert(CQuadtreeObj* pObject, int x, int z, int iSizeX, int iSizeY, int iSizeZ);
    void Reinsert(CQuadtreeObj* pObject, int x, int z, int size);
    bool CheckLinesegment2(SRecurseInfoCompiled* pInfo, V3p pA, V3p pB);
    void CheckCube(SRecurseInfoCompiled* pInfo,
        int iMinX, int iMinY, int iMinZ, int iMaxX, int iMaxY, int iMaxZ);

    CNodeQuad* m_pRoot;
    CMemPool m_tPool;
    int m_iObjects;
    float m_fScale;
    V3 m_vOrigin;
};
#pragma pack(pop)

#endif
