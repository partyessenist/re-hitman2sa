#include "fastlookup.h"
#include "binarytrees.h"
#include "reftab.h"
#include "zstring.h"
#include "engine/system/module_new.h"
#include <string.h>
#ifdef _DEBUG
#include "engine/system/syscom.h"
#include "engine/system/debugbreak.h"
#endif

CFastLookup2::CFastLookup2(int lReftabSize)
{
    m_pChkSumTree = new ZValTree(lReftabSize);
    m_bStatic = false;
    m_bRuntime = false;
}

CFastLookup2::~CFastLookup2()
{
    Clear();
    delete m_pChkSumTree;
}

void CFastLookup2::Clear()
{
    SValNode* node;
    while ((node = static_cast<SValNode*>(m_pChkSumTree->GetTopNode())) != 0)
    {
        LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(node->m_lVal);
        if (!m_bStatic && pList)
        {
            RefRun RRun;
            pList->RunInitNxtRef(&RRun);
            REF* pRef;
            while ((pRef = pList->RunNxtRefPtr(&RRun)) != 0)
                delete[] reinterpret_cast<char*>(*pRef);
        }
        delete pList;
        m_pChkSumTree->Delete(node);
    }
    m_bStatic = false;
    m_bRuntime = false;
}

// The enumerators visit one link per tree node. A collision list can
// contain more entries, which the string-table memory routines retain.
static inline SFastLink* FirstLink(SValNode* node)
{
    LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(node->m_lVal);
    return reinterpret_cast<SFastLink*>(pList->GetRefPtrNr(0));
}

const char* CFastLookup2::GetFirstString() const
{
    SValNode* node = static_cast<SValNode*>(m_pChkSumTree->GetTopNode());
    if (node)
        return static_cast<const char*>(FirstLink(node)->m_pLookup);
    return 0;
}

SBinTreeNode* CFastLookup2::First(const char*& szKey, unsigned int& lVal) const
{
    SValNode* node = static_cast<SValNode*>(m_pChkSumTree->GetTopNode());
    if (node)
    {
        SFastLink* p1 = FirstLink(node);
        szKey = static_cast<const char*>(p1->m_pLookup);
        lVal = p1->m_lVal;
        return node;
    }
    return 0;
}

SBinTreeNode* CFastLookup2::Next(SBinTreeNode* iter, const char*& szKey, unsigned int& lVal) const
{
    SValNode* node = static_cast<SValNode*>(m_pChkSumTree->Next(iter));
    if (node)
    {
        SFastLink* p1 = FirstLink(node);
        szKey = static_cast<const char*>(p1->m_pLookup);
        lVal = p1->m_lVal;
        return node;
    }
    return 0;
}

// The in-memory table carries its own byte count. Both Windows methods
// trust the caller's storage and ignore lSize. LoadFromMem keeps pointers
// into the original block, which must outlive the lookup.
inline unsigned int CFastLookup2::GetFileLen()
{
    unsigned int lSize = 4;
    for (SValNode* p = static_cast<SValNode*>(m_pChkSumTree->GetTopNode()); p;
         p = static_cast<SValNode*>(m_pChkSumTree->Next(p)))
    {
        LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(p->m_lVal);
        lSize += 8; // tree key and collision count
        if (!pList)
        {
#ifdef _DEBUG
            g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("INT3 in %s at line %d", __FILE__, __LINE__);
            ZDebugBreak();
#endif
            continue;
        }
        RefRun RRun;
        pList->RunInitNxtRef(&RRun);
        REF* pRef;
        while ((pRef = pList->RunNxtRefPtr(&RRun)) != 0)
            lSize += reinterpret_cast<SFastLink*>(pRef)->m_lLookupLen + 5; // value and terminating zero
    }
    return lSize;
}

inline unsigned int CFastLookup2::SaveToMem(char* pDst, unsigned int lSize)
{
    unsigned int lOffset = 4;
    for (SValNode* p = static_cast<SValNode*>(m_pChkSumTree->GetTopNode()); p;
         p = static_cast<SValNode*>(m_pChkSumTree->Next(p)))
    {
        LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(p->m_lVal);
#ifdef _DEBUG
        if (!pList)
        {
            g_pSysCom->SetFileAndLine(__FILE__, __LINE__)->UPrintF("INT3 in %s at line %d", __FILE__, __LINE__);
            ZDebugBreak();
        }
#endif
        memcpy(pDst + lOffset, &p->m_lKey, sizeof(p->m_lKey));
        lOffset += 4;
        unsigned int lNrStrings = pList->Count();
        memcpy(pDst + lOffset, &lNrStrings, sizeof(lNrStrings));
        lOffset += 4;
        RefRun RRun;
        pList->RunInitNxtRef(&RRun);
        REF* pRef;
        while ((pRef = pList->RunNxtRefPtr(&RRun)) != 0)
        {
            SFastLink* link = reinterpret_cast<SFastLink*>(pRef);
            memcpy(pDst + lOffset, &link->m_lVal, sizeof(link->m_lVal));
            lOffset += 4;
            memcpy(pDst + lOffset, link->m_pLookup, link->m_lLookupLen + 1);
            lOffset += link->m_lLookupLen + 1;
        }
    }
    memcpy(pDst, &lOffset, sizeof(lOffset));
    return lOffset;
}

inline void CFastLookup2::LoadFromMem(char* pSrc, unsigned int lSize)
{
    Clear();
    unsigned int lSize2;
    memcpy(&lSize2, pSrc, sizeof(lSize2));
    unsigned int lOffset = 4;
    while (lOffset != lSize2)
    {
        // The stored key is skipped. PrepareFastLink recomputes it.
        unsigned int lKey;
        memcpy(&lKey, pSrc + lOffset, sizeof(lKey));
        lOffset += 4;
        unsigned int lNrStrings;
        memcpy(&lNrStrings, pSrc + lOffset, sizeof(lNrStrings));
        lOffset += 4;
        for (unsigned int a = 0; a != lNrStrings; a++)
        {
            unsigned int lVal;
            memcpy(&lVal, pSrc + lOffset, sizeof(lVal));
            lOffset += 4;
            LoadStringVal(pSrc + lOffset, lVal);
            lOffset += strlen(pSrc + lOffset) + 1;
        }
    }
}

void CFastLookup2::Reset()
{
    Clear();
}

inline int CFastLookup2::CalcChkSum(const char* pLookup, int lLookupLen) const
{
    // Full words are little endian. Both targets sign-extend the tail bytes.
    int lChkSum = lLookupLen;
    int l = lLookupLen >> 2;
    for (int a = 0; a != l; ++a)
        lChkSum += reinterpret_cast<const int*>(pLookup)[a];
    for (a = lLookupLen & ~3; a != lLookupLen; ++a)
        lChkSum += pLookup[a];
    return lChkSum;
}

inline SFastLink* CFastLookup2::FindFastLink(LINKREFTAB* pList, const char* pLookup, int lLookupLen) const
{
    SFastLink* pFastLink = 0;
    if (pList)
    {
        RefRun RRun;
        pList->RunInitNxtRef(&RRun);
        REF* pRef;
        while ((pRef = pList->RunNxtRefPtr(&RRun)) != 0)
        {
            SFastLink* link = reinterpret_cast<SFastLink*>(pRef);
            if (link->m_lLookupLen == lLookupLen && !memcmp(link->m_pLookup, pLookup, lLookupLen))
            {
                pFastLink = link;
                break;
            }
        }
    }
    return pFastLink;
}

inline SFastLink* CFastLookup2::PrepareFastLink(const char* pLookup, int lLookupLen)
{
    int lChkSum = CalcChkSum(pLookup, lLookupLen);
    LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(m_pChkSumTree->GetKeyVal(lChkSum));
    SFastLink* pFastLink = 0;
    if (!pList)
    {
        pList = new LINKREFTAB(4, 2);
        m_pChkSumTree->InsertKey(lChkSum, reinterpret_cast<int>(pList));
    }
    else
        pFastLink = FindFastLink(pList, pLookup, lLookupLen);

    if (!pFastLink)
        pFastLink = reinterpret_cast<SFastLink*>(pList->Add(0) - 1);
    else
    {
        if (!m_bStatic)
            delete[] static_cast<char*>(pFastLink->m_pLookup);
        pFastLink->m_pLookup = 0;
    }
    return pFastLink;
}

void CFastLookup2::Set(const char* pLookup, unsigned int lVal)
{
    char* pName = new char[strlen(pLookup) + 1];
    strcpy(pName, pLookup);
    unsigned int lLookupLen = strlen(pName);
    SFastLink* pFastLink = PrepareFastLink(pName, lLookupLen);
    pFastLink->m_lLookupLen = lLookupLen;
    pFastLink->m_pLookup = pName;
    pFastLink->m_lVal = lVal;
    m_bRuntime = true;
}

inline void CFastLookup2::LoadStringVal(char* pLookup, unsigned int lVal)
{
    unsigned int lLookupLen = strlen(pLookup);
    SFastLink* pFastLink = PrepareFastLink(pLookup, lLookupLen);
    pFastLink->m_lLookupLen = lLookupLen;
    pFastLink->m_pLookup = pLookup;
    pFastLink->m_lVal = lVal;
    m_bStatic = true;
}

void CFastLookup2::SetLowerCase(const char* pLookup, unsigned int lVal)
{
    MYSTR sName(pLookup);
    sName.ToLower();
    Set(sName, lVal);
}

void CFastLookup2::Remove(const char* pLookup, int lLookupLen)
{
    if (!lLookupLen)
        lLookupLen = strlen(pLookup);
    int lChkSum = CalcChkSum(pLookup, lLookupLen);
    SValNode* pValNode = static_cast<SValNode*>(m_pChkSumTree->Search(lChkSum));
    if (!pValNode)
        return;
    LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(pValNode->m_lVal);
    if (!pList)
        return;
    SFastLink* pFastLink = FindFastLink(pList, pLookup, lLookupLen);
    if (pFastLink)
    {
        if (!m_bStatic)
            delete[] static_cast<char*>(pFastLink->m_pLookup);
        pList->DelRefPtr(reinterpret_cast<REF*>(pFastLink));
        if (!pList->Count())
        {
            delete pList;
            m_pChkSumTree->Delete(pValNode);
        }
    }
}

void CFastLookup2::RemoveLowerCase(const char* pLookup)
{
    unsigned int lLookupLen = strlen(pLookup);
    MYSTR sName(pLookup);
    sName.ToLower();
    Remove(sName, lLookupLen);
}

unsigned int CFastLookup2::GetLowerCase(const char* pLookup)
{
    MYSTR sName(pLookup);
    sName.ToLower();
    return Get(sName);
}

unsigned int CFastLookup2::Get(const char* pLookup) const
{
    unsigned int lLookupLen = strlen(pLookup);
    int lChkSum = CalcChkSum(pLookup, lLookupLen);
    LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(m_pChkSumTree->GetKeyVal(lChkSum));
    if (!pList)
        return 0;
    SFastLink* pFastLink = FindFastLink(pList, pLookup, lLookupLen);
    return pFastLink ? pFastLink->m_lVal : 0;
}

inline bool CFastLookup2::Exists(const char* pLookup)
{
    unsigned int lLookupLen = strlen(pLookup);
    int lChkSum = CalcChkSum(pLookup, lLookupLen);
    LINKREFTAB* pList = reinterpret_cast<LINKREFTAB*>(m_pChkSumTree->GetKeyVal(lChkSum));
    if (FindFastLink(pList, pLookup, lLookupLen))
        return true;
    return false;
}

#include "fastlookup_tree.inl"
