#include "zmalloc.h"
#include "zcolormask.h"
#include "engine/system/module_arrays.h"
#include "engine/system/module_debug.h"
#include "engine/system/sysmemnew.h"
#include <string.h>

void ZMalloc::MarkUsed(void* p)
{
    SBinTreeNode* pNode = reinterpret_cast<SBinTreeNode*>(
        m_SVEDIGALLOC_FREEPTRS_BinTreeNodes[m_SVEDIGALLOC_NR_USEDPTRS_BinTreeNodes++]);
    pNode->m_lKey = reinterpret_cast<int>(p);
    m_MallocedBlocks.Insert(pNode);
}

SMallocBin* ZMalloc::GetMallocBin()
{
    if (m_lFreeMallocBinStackPos)
        return m_FreeMallocBinList[--m_lFreeMallocBinStackPos];
    SMallocBin* pBin = reinterpret_cast<SMallocBin*>(
        m_SVEDIGALLOC_FREEPTRS_MallocBinStruct[m_SVEDIGALLOC_NR_USEDPTRS_MallocBinStruct++]);
    MarkUsed(pBin);
    return pBin;
}

SMallocBin* ZMalloc::AddHeaderToBin(SMallocFreeHeader* pHeader)
{
    int lSize = pHeader->m_lSize;
    SMallocBin* pBin = static_cast<SMallocBin*>(m_FreeBins.Search(lSize));
    if (!pBin)
    {
        pBin = GetMallocBin();
        pBin->m_lKey = lSize;
        pBin->m_pFirst = 0;
        m_FreeBins.Insert(pBin);
    }
    pHeader->m_pPrv = 0;
    pHeader->m_pNxt = pBin->m_pFirst;
    pBin->m_pFirst = pHeader;
    if (pHeader->m_pNxt)
        pHeader->m_pNxt->m_pPrv = pHeader;
    return pBin;
}

static inline SMallocHeader* NextHeader(SMallocHeader* pHeader, int lSize)
{
    return reinterpret_cast<SMallocHeader*>(reinterpret_cast<char*>(pHeader + 1) + lSize);
}

SMallocBin* ZMalloc::AddFreeBlock(SMallocBlockHeader* pBlockHeader, unsigned int lSize)
{
    memset(pBlockHeader, 0, lSize);
    pBlockHeader->m_lSize = lSize;
    pBlockHeader->m_pPrv = 0;
    pBlockHeader->m_pNxt = 0;
    SMallocFreeHeader* pHeader = reinterpret_cast<SMallocFreeHeader*>(pBlockHeader + 1);
    ++m_lCurNrPools;
    lSize -= sizeof(SMallocBlockHeader) + 2 * sizeof(SMallocHeader);
    pHeader->m_lSize = lSize;
    pHeader->m_lPrvSize = 0;
    SMallocHeader* pEnd = NextHeader(pHeader, lSize);
    pEnd->m_lSize = 0;
    pEnd->m_lPrvSize = lSize;
    return AddHeaderToBin(pHeader);
}

// The shared prefixes and two unsigned locals named a in each SLUS
// constructor suggest a macro. Its spelling and boundary are inferred.
#define REH2_SVEDIGALLOC_INIT(name, type) \
    do \
    { \
        const unsigned int count = sizeof(m_SVEDIGALLOC_FREEBUF_##name) / sizeof(type); \
        for (unsigned int a = 0; a < count; ++a) \
            m_SVEDIGALLOC_FREEPTRS_##name[a] = m_SVEDIGALLOC_FREEBUF_##name + a * sizeof(type); \
        m_SVEDIGALLOC_NR_USEDPTRS_##name = 0; \
        m_SVEDIGALLOC_MAX_NR_ELEMS_##name = count; \
    } while (0)

ZMalloc::ZMalloc(char* pStartAddr, int lSize, unsigned int lReadOutItemSize)
{
    m_lNrAllocs = 0;
    m_lOldReadOutItemSize = lReadOutItemSize;
    m_lMark = -1;
    m_pPreAllocedBlock = reinterpret_cast<SMallocBlockHeader*>(-1);
    m_pOldpStartAddr = pStartAddr;
    m_lOldSize = lSize;
    m_pFirstUsedBlockHeader = 0;
    m_lNrUsedBlocks = 0;
    m_bAllocBackward = false;
    m_lTotalUsed = 0;
    m_lTotalMalloced = lSize;
    m_lExtraBlockStackNr = 0;
    m_bLock = false;
    m_lFreeMallocBinStackPos = 0;
    m_lCurNrPools = 0;

    REH2_SVEDIGALLOC_INIT(BinTreeNodes, SBinTreeNode);
    REH2_SVEDIGALLOC_INIT(MallocBinStruct, SMallocBin);
    m_sAllocColor = 0x4210;
    if (lSize != -1)
        SetAllocArea(pStartAddr, lSize);
}

#undef REH2_SVEDIGALLOC_INIT

unsigned int ZMalloc::GetNrAllocs()
{
    return m_lNrAllocs;
}

inline void ZMalloc::Reset()
{
    ConstructorCall3(this, m_pOldpStartAddr, m_lOldSize, m_lOldReadOutItemSize);
}

int ZMalloc::SetMark(int lMark)
{
    int lOldMark = m_lMark;
    m_lMark = lMark;
    return lOldMark;
}

inline SMallocBlockHeader** ZMalloc::SnapshotBlocks(unsigned int& b)
{
    SMallocBlockHeader** pUsedBlockHeaders = new SMallocBlockHeader*[m_lNrUsedBlocks];
    b = 0;
    for (SMallocBlockHeader* pUsedBlockHeader = m_pFirstUsedBlockHeader;
         pUsedBlockHeader; pUsedBlockHeader = pUsedBlockHeader->m_pNxt)
        pUsedBlockHeaders[b++] = pUsedBlockHeader;
    return pUsedBlockHeaders;
}

// Skip the free neighbor before a release can merge it into the current block.
static inline SMallocHeader* AfterAllocation(SMallocHeader* pHeader, int lSize)
{
    SMallocHeader* pNxtHeader = NextHeader(pHeader, -lSize);
    if (pNxtHeader->m_lSize > 0)
        pNxtHeader = NextHeader(pNxtHeader, pNxtHeader->m_lSize);
    return pNxtHeader;
}

void ZMalloc::FreeMarked(int lMark)
{
    unsigned int b;
    SMallocBlockHeader** pUsedBlockHeaders = SnapshotBlocks(b);
    for (unsigned int a = 0; a != b; ++a)
    {
        SMallocHeader* pHeader = reinterpret_cast<SMallocHeader*>(pUsedBlockHeaders[a] + 1);
        while (pHeader->m_lSize)
        {
            int lSize = pHeader->m_lSize;
            if (lSize > 0)
                pHeader = NextHeader(pHeader, lSize);
            else
            {
                SMallocHeader* pNxtHeader = AfterAllocation(pHeader, lSize);
                if (pHeader->m_lMark == lMark)
                    Free(pHeader + 1);
                pHeader = pNxtHeader;
            }
        }
    }
    delete[] pUsedBlockHeaders;
}

inline void ZMalloc::CheckAll()
{
    m_FreeBins.CheckLinks();
}

void ZMalloc::CheckAll2()
{
    unsigned int b;
    SMallocBlockHeader** pUsedBlockHeaders = SnapshotBlocks(b);
    for (unsigned int a = 0; a != b; ++a)
    {
        SMallocHeader* pHeader = reinterpret_cast<SMallocHeader*>(pUsedBlockHeaders[a] + 1);
        while (pHeader->m_lSize)
        {
            int lSize = pHeader->m_lSize;
            if (lSize > 0)
                pHeader = NextHeader(pHeader, lSize);
            else
            {
                pHeader = AfterAllocation(pHeader, lSize);
            }
        }
    }
    delete[] pUsedBlockHeaders;
}

int ZMalloc::SetAllocDirection(int lDirection)
{
    int lRemDirection = 0;
    if (m_bAllocBackward)
        lRemDirection = -1;
    m_bAllocBackward = false;
    if (lDirection < 0)
        m_bAllocBackward = true;
    return lRemDirection;
}

// SLUS returns zero here. The retail Windows layout also lacks the
// earlier readout buffer, and GetReadOutBlock below returns null.
inline unsigned int ZMalloc::GetReadoutItemSize()
{
    return 0;
}

inline void ZMalloc::SetAllocArea(char* pStartAddr, unsigned int lSize)
{
    m_pPreAllocedBlock = reinterpret_cast<SMallocBlockHeader*>(pStartAddr);
    AddFreeBlock(m_pPreAllocedBlock, lSize);
}

unsigned int ZMalloc::SetAllocColor(unsigned int lColor)
{
    unsigned int lOldColor = m_sAllocColor;
    ZColorMask ColorMask;
    ColorMask.InitSrc(0xff0000, 0xff00, 0xff, 0xff000000);
    ColorMask.InitDst(0x7c00, 0x3e0, 0x1f, 0x8000);
    m_sAllocColor = ColorMask.SrcToDst(lColor, false);
    ColorMask.InitSrc(0x7c00, 0x3e0, 0x1f, 0x8000);
    ColorMask.InitDst(0xff0000, 0xff00, 0xff, 0xff000000);
    return ColorMask.SrcToDst(lOldColor, false);
}

void ZMalloc::ColorMemBlock(const char*, unsigned int, unsigned int)
{
}

unsigned int* ZMalloc::GetReadOutBlock() const
{
    return 0;
}

// The PS2 wrappers have extra platform work on the second path. The
// Windows build retains the test but uses the CRT on both paths.
static inline void MyFree(void* p)
{
    if (reinterpret_cast<const unsigned int*>(malloc)[6] != 13)
        free(static_cast<void**>(p)[-1]);
    else
        free(static_cast<void**>(p)[-1]);
}

static __forceinline void* MyMalloc(unsigned int lSize)
{
    void* p;
    if (reinterpret_cast<const unsigned int*>(malloc)[6] != 13)
        p = malloc(lSize + 32);
    else
        p = malloc(lSize + 32);
    void** aligned = reinterpret_cast<void**>((reinterpret_cast<unsigned int>(p) + sizeof(void*) + 15) & ~15);
    aligned[-1] = p;
    return aligned;
}

const unsigned int PoolSize = 2 * 1024 * 1024;

inline SMallocBin* ZMalloc::AddFreeBlock()
{
    m_lTotalMalloced += PoolSize;
    SMallocBlockHeader* pBlockHeader;
    if (m_lExtraBlockStackNr)
        pBlockHeader = static_cast<SMallocBlockHeader*>(m_pExtraBlock[--m_lExtraBlockStackNr]);
    else
    {
        if (m_lCurNrPools >= 10000)
            return 0;
        pBlockHeader = static_cast<SMallocBlockHeader*>(MyMalloc(PoolSize));
        MarkUsed(pBlockHeader);
    }
    return AddFreeBlock(pBlockHeader, PoolSize);
}

inline unsigned int ZMalloc::GetLargestFreeBlockSize()
{
    SBinTreeNode* pTop = m_FreeBins.GetTopNode();
    return pTop ? m_FreeBins.Maximum(pTop)->m_lKey : 0;
}

inline SMallocBin* ZMalloc::GetFreeBin(int lSize)
{
    SMallocBin* pBin = static_cast<SMallocBin*>(m_FreeBins.SearchLargerOrSame(lSize + sizeof(SMallocHeader)));
    if (!pBin)
    {
        pBin = AddFreeBlock();
        if (!pBin)
        {
            g_pSysMem->PrintStatus();
            ModuleDebugBreak();
        }
    }
    if (!pBin || pBin->m_pFirst->m_lSize < lSize)
        ModuleDebugBreak();
    return pBin;
}

void ZMalloc::PrintStatus()
{
}

void ZMallocTree::CopyData(SBinTreeNode* pDst, SBinTreeNode* pSrc)
{
    static_cast<SMallocBin*>(pDst)->m_pFirst = static_cast<SMallocBin*>(pSrc)->m_pFirst;
}

void* ZMalloc::Malloc(int lSize)
{
    SMallocHeader* pUsedHeader;
    ++m_lNrAllocs;
    if (!lSize)
        return 0;
    lSize = (lSize + 15) & ~15;
    if (m_bLock || lSize > PoolSize - sizeof(SMallocBlockHeader) - 2 * sizeof(SMallocHeader))
    {
        pUsedHeader = static_cast<SMallocHeader*>(MyMalloc(lSize + sizeof(SMallocHeader)));
        pUsedHeader->m_lSize = -lSize;
        pUsedHeader->m_lPrvSize = -1;
        return pUsedHeader + 1;
    }
    m_bLock = true;
    SMallocBin* pBin = GetFreeBin(lSize);
    SMallocFreeHeader* pFreeHeader = pBin->m_pFirst;
    if (pFreeHeader->m_lSize < lSize)
        ModuleDebugBreak();
    RemoveFreeHeaderFromBins(pFreeHeader, pBin);
    SMallocHeader* pNxtHeader = NextHeader(pFreeHeader, pFreeHeader->m_lSize);
    if (pNxtHeader->m_lPrvSize != pFreeHeader->m_lSize)
        ModuleDebugBreak();
    if (pNxtHeader->m_lPrvSize < 0)
        ModuleDebugBreak();
    if (!pFreeHeader->m_lPrvSize && !pNxtHeader->m_lSize)
    {
        SMallocBlockHeader* pBlockHeader = reinterpret_cast<SMallocBlockHeader*>(pFreeHeader) - 1;
        pBlockHeader->m_pNxt = m_pFirstUsedBlockHeader;
        pBlockHeader->m_pPrv = 0;
        if (pBlockHeader->m_pNxt)
            pBlockHeader->m_pNxt->m_pPrv = pBlockHeader;
        m_pFirstUsedBlockHeader = pBlockHeader;
        ++m_lNrUsedBlocks;
    }
    if (m_bAllocBackward)
        pUsedHeader = MallocBackward(pFreeHeader, lSize);
    else
        pUsedHeader = MallocForward(pFreeHeader, lSize);
    if (pUsedHeader)
        ++pUsedHeader;
    return pUsedHeader;
}

inline void ZMalloc::MarkFree(void* p)
{
    SBinTreeNode* pNode = m_MallocedBlocks.Search(reinterpret_cast<int>(p));
    if (!pNode)
        ModuleDebugBreak();
    --m_SVEDIGALLOC_NR_USEDPTRS_BinTreeNodes;
    m_SVEDIGALLOC_FREEPTRS_BinTreeNodes[m_SVEDIGALLOC_NR_USEDPTRS_BinTreeNodes] =
        reinterpret_cast<char*>(m_MallocedBlocks.Delete(pNode));
}

inline SMallocHeader* ZMalloc::FinishAllocation(SMallocHeader* pFreeHeader, int lSize)
{
    pFreeHeader->m_lSize = -lSize;
    m_lTotalUsed += lSize + sizeof(SMallocHeader);
    m_bLock = false;
    pFreeHeader->m_lMark = m_lMark;
    return pFreeHeader;
}

SMallocHeader* ZMalloc::MallocForward(SMallocFreeHeader* pFreeHeader, int lSize)
{
    int lSizeRemaining = pFreeHeader->m_lSize - lSize;
    if (lSizeRemaining > sizeof(SMallocFreeHeader))
    {
        SMallocFreeHeader* pHeader = static_cast<SMallocFreeHeader*>(NextHeader(pFreeHeader, lSize));
        pHeader->m_lSize = lSizeRemaining - sizeof(SMallocHeader);
        pHeader->m_lPrvSize = -lSize;
        AddHeaderToBin(pHeader);
        NextHeader(pHeader, lSizeRemaining - sizeof(SMallocHeader))->m_lPrvSize =
            lSizeRemaining - sizeof(SMallocHeader);
    }
    else
    {
        lSize += lSizeRemaining;
        NextHeader(pFreeHeader, lSize)->m_lPrvSize = -lSize;
    }
    return FinishAllocation(pFreeHeader, lSize);
}

SMallocHeader* ZMalloc::MallocBackward(SMallocFreeHeader* pFreeHeader, int lSize)
{
    int lSizeRemaining = pFreeHeader->m_lSize - lSize;
    if (lSizeRemaining > sizeof(SMallocFreeHeader))
    {
        pFreeHeader->m_lSize = lSizeRemaining - sizeof(SMallocHeader);
        SMallocFreeHeader* pHeader = reinterpret_cast<SMallocFreeHeader*>(
            reinterpret_cast<char*>(pFreeHeader) + lSizeRemaining);
        pHeader->m_lPrvSize = lSizeRemaining - sizeof(SMallocHeader);
        pHeader->m_lSize = -lSize;
        AddHeaderToBin(pFreeHeader);
        pFreeHeader = pHeader;
        NextHeader(pFreeHeader, lSize)->m_lPrvSize = -lSize;
    }
    else
    {
        lSize += lSizeRemaining;
        NextHeader(pFreeHeader, lSize)->m_lPrvSize = -lSize;
    }
    return FinishAllocation(pFreeHeader, lSize);
}

inline void ZMalloc::FreeMallocBin(SMallocBin* pBin)
{
    if (m_lFreeMallocBinStackPos == 100)
    {
        m_SVEDIGALLOC_FREEPTRS_MallocBinStruct[--m_SVEDIGALLOC_NR_USEDPTRS_MallocBinStruct] =
            reinterpret_cast<char*>(pBin);
        MarkFree(pBin);
    }
    else
        m_FreeMallocBinList[m_lFreeMallocBinStackPos++] = pBin;
}

inline unsigned int ZMalloc::AllocSize(void* p)
{
    return -static_cast<SMallocHeader*>(p)[-1].m_lSize;
}

void ZMalloc::Free(void* p)
{
    --m_lNrAllocs;
    SMallocHeader* pUsedHeader = static_cast<SMallocHeader*>(p) - 1;
    int lSize = -pUsedHeader->m_lSize;
    if (lSize < 0)
        ModuleDebugBreak();
    if (pUsedHeader->m_lPrvSize == -1)
    {
        MyFree(pUsedHeader);
        return;
    }
    m_lTotalUsed -= lSize + sizeof(SMallocHeader);
    pUsedHeader->m_lSize = lSize;
    SMallocFreeHeader* pFreeHeader = static_cast<SMallocFreeHeader*>(pUsedHeader);
    int lPrvSize = pFreeHeader->m_lPrvSize;
    if (lPrvSize < 0)
        lPrvSize = -lPrvSize;
    SMallocFreeHeader* pPrvHeader = 0;
    if (lPrvSize)
        pPrvHeader = reinterpret_cast<SMallocFreeHeader*>(
            reinterpret_cast<char*>(pFreeHeader) - lPrvSize - sizeof(SMallocHeader));
    SMallocFreeHeader* pNxtHeader = static_cast<SMallocFreeHeader*>(NextHeader(pFreeHeader, lSize));
    if (pNxtHeader->m_lPrvSize != -lSize)
        ModuleDebugBreak();
    if (pPrvHeader && pPrvHeader->m_lSize != pFreeHeader->m_lPrvSize)
        ModuleDebugBreak();
    if (pFreeHeader->m_lPrvSize > 0)
    {
        if (!pPrvHeader)
            ModuleDebugBreak();
        if (pPrvHeader->m_lSize != pFreeHeader->m_lPrvSize)
            ModuleDebugBreak();
        RemoveFreeHeaderFromBins(pPrvHeader);
        lSize += pPrvHeader->m_lSize + sizeof(SMallocHeader);
        pFreeHeader = pPrvHeader;
        pFreeHeader->m_lSize = lSize;
    }
    pNxtHeader->m_lPrvSize = lSize;
    if (pNxtHeader->m_lSize > 0)
    {
        if (0 > pNxtHeader->m_lSize)
            ModuleDebugBreak();
        RemoveFreeHeaderFromBins(pNxtHeader);
        lSize += pNxtHeader->m_lSize + sizeof(SMallocHeader);
        pNxtHeader = static_cast<SMallocFreeHeader*>(NextHeader(pFreeHeader, lSize));
        pNxtHeader->m_lPrvSize = lSize;
    }
    pFreeHeader->m_lSize = lSize;
    SMallocBlockHeader* pBlockHeader = reinterpret_cast<SMallocBlockHeader*>(pFreeHeader) - 1;
    if (pBlockHeader != m_pPreAllocedBlock && !pFreeHeader->m_lPrvSize && !pNxtHeader->m_lSize)
    {
        if (pBlockHeader->m_pPrv)
            pBlockHeader->m_pPrv->m_pNxt = pBlockHeader->m_pNxt;
        else
            m_pFirstUsedBlockHeader = pBlockHeader->m_pNxt;
        if (pBlockHeader->m_pNxt)
            pBlockHeader->m_pNxt->m_pPrv = pBlockHeader->m_pPrv;
        --m_lNrUsedBlocks;
        m_lTotalMalloced -= pFreeHeader->m_lSize + sizeof(SMallocBlockHeader) + 2 * sizeof(SMallocHeader);
        if (m_lExtraBlockStackNr == 11)
        {
            MyFree(pBlockHeader);
            MarkFree(pBlockHeader);
            --m_lCurNrPools;
        }
        else
            m_pExtraBlock[m_lExtraBlockStackNr++] = pBlockHeader;
    }
    else
        AddHeaderToBin(pFreeHeader);
}

void ZMalloc::RemoveFreeHeaderFromBins(SMallocFreeHeader* pFreeHeader, SMallocBin* pBin)
{
    if (pFreeHeader->m_lSize < 0)
        ModuleDebugBreak();
    if (!pBin)
        pBin = static_cast<SMallocBin*>(m_FreeBins.Search(pFreeHeader->m_lSize));
    if (pFreeHeader->m_pPrv)
        pFreeHeader->m_pPrv->m_pNxt = pFreeHeader->m_pNxt;
    else
        pBin->m_pFirst = pFreeHeader->m_pNxt;
    if (pFreeHeader->m_pNxt)
        pFreeHeader->m_pNxt->m_pPrv = pFreeHeader->m_pPrv;
    if (!pBin->m_pFirst)
        FreeMallocBin(static_cast<SMallocBin*>(m_FreeBins.Delete(pBin)));
}
