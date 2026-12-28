#ifndef REH2_TREECOMMON_H
#define REH2_TREECOMMON_H

#include "tempstripsuniqueid.h"
#include "zmath_types.h"

struct COLI;
struct ZNodeCompiled;
struct CNodeQuad;
class ZBaseGeom;
struct SRecurseInfoCompiled;

struct SLineImpact
{
    float fPercent;
    V3 vPosition;
    ZBaseGeom* pBaseGeom;
};

// PS2 type 782 in zanimfile.cpp supplies the fields after SLineImpact.
// The Windows ChkLineColi caller also checks the final cache offset.
struct SExtendedImpactInfo : SLineImpact
{
    V3 vP1, vP2, vP3;
    int lTriangleNr;
    unsigned int m_BoneId;
    STempStripsUniqueId m_HitCache;
};

typedef bool __fastcall pChkFunction(unsigned int, struct SOctreeChk*);

inline int TreeCell(float value, float origin, float scale)
{
    return static_cast<int>((value - origin) * scale + 32768.0f);
}

// Both tree classes use the same origin-relative integer grid.
template<class Tree>
inline void ConvertTreePosition(Tree& tree, int* vPos, const float* pPos, const float* origin)
{
    vPos[0] = tree.ConvToOCS(pPos[0], origin[0]);
    vPos[1] = tree.ConvToOCS(pPos[1], origin[1]);
    vPos[2] = tree.ConvToOCS(pPos[2], origin[2]);
}

struct CObjectInfo
{
    unsigned int iID;
    unsigned short iMinX, iMinY, iMinZ;
    unsigned short iMaxX, iMaxY, iMaxZ;
};

inline bool CObjectInfo_IsOverlapAABB(const CObjectInfo* pObject, int iMinX, int iMinY, int iMinZ,
    int iMaxX, int iMaxY, int iMaxZ)
{
    return iMinX < pObject->iMaxX && iMaxX > pObject->iMinX &&
           iMinY < pObject->iMaxY && iMaxY > pObject->iMinY &&
           iMinZ < pObject->iMaxZ && iMaxZ > pObject->iMinZ;
}

struct CTreeObject
{
    explicit CTreeObject(int iID)
    {
        m_pNext = 0;
        m_pPrev = 0;
        m_tInfo.iID = iID;
    }

    CTreeObject* m_pNext;
    CTreeObject* m_pPrev;
    CObjectInfo m_tInfo;
};

struct CTreeObjectList
{
private:
    CTreeObject* m_pHead;

public:
    void Init() { m_pHead = 0; }
    bool IsEmpty() const { return m_pHead == 0; }
    CTreeObject* GetHead() const { return m_pHead; }
    void Attach(CTreeObject* pObject)
    {
        if (m_pHead)
            m_pHead->m_pPrev = pObject;
        pObject->m_pNext = m_pHead;
        pObject->m_pPrev = 0;
        m_pHead = pObject;
    }
    void Detach(CTreeObject* pObject)
    {
        if (pObject->m_pPrev)
            pObject->m_pPrev->m_pNext = pObject->m_pNext;
        else
            m_pHead = pObject->m_pNext;
        if (pObject->m_pNext)
            pObject->m_pNext->m_pPrev = pObject->m_pPrev;
    }
};

struct SOctreeChk
{
    float fResT;
    pChkFunction* pChkFunc;
    void* pUserData;
};

struct SRecurseInfoCompiled : SOctreeChk
{
    SRecurseInfoCompiled();
    explicit SRecurseInfoCompiled(SExtendedImpactInfo* pImp);
    explicit SRecurseInfoCompiled(COLI* pColi);

    void* pxBasePtrNodes;
    void* pxBasePtrObjects;
    int iMinX, iMinY, iMinZ;
    int iMaxX, iMaxY, iMaxZ;
    int iDepth;
    V3p pA;
    V3p pB;
    LV3 vPos;
};

class REFTAB;

struct STreeGetAll : SRecurseInfoCompiled
{
    REFTAB* Geoms;
};

struct STreeGetRightType : SRecurseInfoCompiled
{
    ZBaseGeom** pGeomList;
    ZBaseGeom** pGeomListEnd;
    unsigned int lNrGeomsInList;
    unsigned int lGeomConMask;

    void Init(ZBaseGeom** begin, ZBaseGeom** end, unsigned int mask);
};

struct SGeomBoundCubeChk : SRecurseInfoCompiled
{
    unsigned int GeomConOn;
    ZBaseGeom** pGeomList;
    ZBaseGeom** pGeomListEnd;
    unsigned int lNrGeomsInList;
};

bool __fastcall TreeGetAllCallBack(unsigned int lID, SOctreeChk* pDat);
bool __fastcall TreeGetRightTypeCallBack(unsigned int lID, SOctreeChk* pDat);

inline void STreeGetRightType::Init(ZBaseGeom** begin, ZBaseGeom** end, unsigned int mask)
{
    pChkFunc = TreeGetRightTypeCallBack;
    lNrGeomsInList = 0;
    pGeomList = begin;
    pGeomListEnd = end;
    lGeomConMask = mask;
}

class ZROOM;
struct SUniqueSubStripInfo;

#pragma pack(push, 1)
struct SStripLineChk : SRecurseInfoCompiled
{
    SStripLineChk(SExtendedImpactInfo* impact) : SRecurseInfoCompiled(impact) {}

    SExtendedImpactInfo* pImpact;
    char* pUniqueSubStripInfo;
    V3 vStart, vVect;
    bool bBothSides;
    unsigned int ColiMask;

    void Init(SExtendedImpactInfo* impact, SUniqueSubStripInfo* strips,
        bool bothSides, unsigned int mask);
};

struct SGeomLineChk : SRecurseInfoCompiled
{
    SGeomLineChk(SExtendedImpactInfo* impact) : SRecurseInfoCompiled(impact) {}

    V3 vStart, vVect;
    unsigned int GeomConMask;
    SStripLineChk* pStripLineChk;
};

struct SRoomLineChk : SRecurseInfoCompiled
{
    SRoomLineChk(SExtendedImpactInfo* impact) : SRecurseInfoCompiled(impact) {}

    V3 vStart, vVect;
    unsigned int eGTT;
    SGeomLineChk* pGeomLineChk;
    char* m_pRoomTreePtr;
    ZROOM* m_pWorkRoomList[16];
    unsigned int m_lCurWorkRoom;
    bool m_bWorkRoomsWrapAround;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct SlocSubNode
{
    float fT;
    void* pNode;
    unsigned char uBits;
};
#pragma pack(pop)

int __fastcall Log2(unsigned int iVal);
void __fastcall AddToHeap(SlocSubNode* pQueue, int iQueueLength, SlocSubNode& subNode);
void __fastcall Heapify(SlocSubNode* pQueue, int iQueueLength, int iNode);
SlocSubNode __fastcall ExtractMin(SlocSubNode* pQueue, int iQueueLength);

#endif
