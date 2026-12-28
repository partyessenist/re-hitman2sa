#include "treecommon.h"
#include "treecommon_inline.h"
#include "extpolymath.h"
#include "reftab.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"

bool __fastcall TreeGetAllCallBack(unsigned int lID, SOctreeChk* pDat)
{
    static_cast<STreeGetAll*>(pDat)->Geoms->Add(lID);
    return true;
}

bool __fastcall TreeGetRightTypeCallBack(unsigned int lID, SOctreeChk* pDat)
{
    STreeGetRightType* pDat2 = static_cast<STreeGetRightType*>(pDat);
    ZBaseGeom* pBaseGeom = g_pSysInterface->m_engine->GeomRefToBasePtr(lID);
    return CollectTreeGeom(pDat2, pBaseGeom, pDat2->lGeomConMask);
}

SRecurseInfoCompiled::SRecurseInfoCompiled(SExtendedImpactInfo* pImp)
{
    fResT = pImp->fPercent;
}

inline SRecurseInfoCompiled::SRecurseInfoCompiled(COLI* pColi)
{
    fResT = pColi->t;
}

SRecurseInfoCompiled::SRecurseInfoCompiled()
{
    fResT = 1.0f;
}

int __fastcall Log2(unsigned int iVal)
{
    int bit = 31;
    unsigned int mask = 0x80000000;
    while (!(iVal & mask))
    {
        mask >>= 1;
        --bit;
    }
    return bit;
}

void __fastcall AddToHeap(SlocSubNode* pQueue, int iQueueLength, SlocSubNode& subNode)
{
    int i = iQueueLength;
    while (i > 0)
    {
        int parent = i >> 1;
        if (!(pQueue[parent].fT > subNode.fT))
            break;
        pQueue[i] = pQueue[parent];
        i >>= 1;
    }
    pQueue[i] = subNode;
}

void __fastcall Heapify(SlocSubNode* pQueue, int iQueueLength, int iNode)
{
    for (;;)
    {
        int l = iNode << 1;
        int r = iNode * 2 + 1;
        int smallest = r <= iQueueLength && pQueue[r].fT < pQueue[iNode].fT ? r : iNode;
        if (l <= iQueueLength && pQueue[l].fT < pQueue[smallest].fT)
            smallest = l;
        if (smallest == iNode)
            return;
        SlocSubNode sTmp = pQueue[iNode];
        pQueue[iNode] = pQueue[smallest];
        pQueue[smallest] = sTmp;
        iNode = smallest;
    }
}

SlocSubNode __fastcall ExtractMin(SlocSubNode* pQueue, int iQueueLength)
{
    SlocSubNode sResNode = pQueue[0];
    pQueue[0] = pQueue[iQueueLength - 1];
    Heapify(pQueue - 1, iQueueLength - 1, 1);
    return sResNode;
}
