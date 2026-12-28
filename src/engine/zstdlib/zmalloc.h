#ifndef REH2_ZMALLOC_H
#define REH2_ZMALLOC_H

#include "binarytrees.h"

// PS2 zmalloc.cpp, FDR 1758. The Windows allocation header has two
// extra words. The mark is at +4 and the first word remains unidentified.
#pragma pack(push, 1)
struct SMallocBlockHeader
{
    SMallocBlockHeader* m_pPrv;
    SMallocBlockHeader* m_pNxt;
    unsigned int m_lSize;
    unsigned int lDummy2;
};

struct SMallocHeader
{
    unsigned int m_unknown_0000;
    int m_lMark;
    int m_lSize;
    int m_lPrvSize;
};

struct SMallocFreeHeader : SMallocHeader
{
    SMallocFreeHeader* m_pPrv;
    SMallocFreeHeader* m_pNxt;
};

struct SMallocBin : SBinTreeNode
{
    SMallocFreeHeader* m_pFirst;
};

class ZMallocTree : public ZRBTree
{
protected:
    virtual void CopyData(SBinTreeNode* pDst, SBinTreeNode* pSrc);
};

class ZMalloc
{
public:
    ZMalloc(char* pStartAddr, int lSize, unsigned int lReadOutItemSize);
    ~ZMalloc();
    unsigned int GetNrAllocs();
    void Reset();
    int SetAllocDirection(int lDirection);
    unsigned int GetReadoutItemSize();
    void SetAllocArea(char* pStartAddr, unsigned int lSize);
    unsigned int SetAllocColor(unsigned int lColor);
    // Provisional names for the Windows mark operations.
    int SetMark(int lMark);
    void FreeMarked(int lMark);
    void CheckAll();
    void CheckAll2();
    unsigned int AllocSize(void* p);
    void Free(void* p);
    void* Malloc(int lSize);
    void PrintStatus();
    void ColorMemBlock(const char* ptr, unsigned int size, unsigned int color);
    unsigned int* GetReadOutBlock() const;

    __forceinline SMallocBin* AddFreeBlock(SMallocBlockHeader* pBlockHeader, unsigned int lSize);
    __forceinline SMallocBin* AddHeaderToBin(SMallocFreeHeader* pHeader);
    __forceinline SMallocBin* GetMallocBin();
    SMallocHeader* MallocForward(SMallocFreeHeader* pFreeHeader, int lSize);
    SMallocHeader* MallocBackward(SMallocFreeHeader* pFreeHeader, int lSize);
    void RemoveFreeHeaderFromBins(SMallocFreeHeader* pFreeHeader, SMallocBin* pBin = 0);
    __forceinline void MarkUsed(void* p);
    unsigned int GetLargestFreeBlockSize();
    SMallocBin* GetFreeBin(int lSize);
    SMallocBin* AddFreeBlock();
    void MarkFree(void* p);
    void FreeMallocBin(SMallocBin* pBin);

    int m_lTotalUsed;
    int m_lTotalMalloced;
    // First stack entry at +8. The next array starts at +0x34.
    void* m_pExtraBlock[11];
    SMallocBin* m_FreeMallocBinList[100];
    int m_lFreeMallocBinStackPos;
    int m_lExtraBlockStackNr;
    ZMallocTree m_FreeBins;
    bool m_bLock;
    ZRBTree m_MallocedBlocks;
    unsigned int m_lCurNrPools;

protected:
    unsigned int m_lNrAllocs;
    SMallocBlockHeader* m_pPreAllocedBlock;
    unsigned int m_sAllocColor;
    bool m_bAllocBackward;
    int m_lMark;
    SMallocBlockHeader* m_pFirstUsedBlockHeader;
    unsigned int m_lNrUsedBlocks;
    // The SLUS records describe byte buffers and char* slots.
    char m_SVEDIGALLOC_FREEBUF_BinTreeNodes[1024 * sizeof(SBinTreeNode)];
    char* m_SVEDIGALLOC_FREEPTRS_BinTreeNodes[1024];
    unsigned int m_SVEDIGALLOC_NR_USEDPTRS_BinTreeNodes;
    unsigned int m_SVEDIGALLOC_MAX_NR_ELEMS_BinTreeNodes;
    char m_SVEDIGALLOC_FREEBUF_MallocBinStruct[768 * sizeof(SMallocBin)];
    char* m_SVEDIGALLOC_FREEPTRS_MallocBinStruct[768];
    unsigned int m_SVEDIGALLOC_NR_USEDPTRS_MallocBinStruct;
    unsigned int m_SVEDIGALLOC_MAX_NR_ELEMS_MallocBinStruct;
    char* m_pOldpStartAddr;
    int m_lOldSize;
    unsigned int m_lOldReadOutItemSize;

private:
    SMallocHeader* FinishAllocation(SMallocHeader* pFreeHeader, int lSize);
    SMallocBlockHeader** SnapshotBlocks(unsigned int& b);
};
#pragma pack(pop)

// SLUS 0x3c73e0 and earlier Windows 0x611a40. No retained retail call.
inline ZMalloc::~ZMalloc()
{
    SBinTreeNode* pNode;
    while ((pNode = m_MallocedBlocks.GetTopNode()) != 0)
    {
        m_SVEDIGALLOC_FREEPTRS_MallocBinStruct[--m_SVEDIGALLOC_NR_USEDPTRS_MallocBinStruct] =
            reinterpret_cast<char*>(pNode->m_lKey);
        m_SVEDIGALLOC_FREEPTRS_BinTreeNodes[--m_SVEDIGALLOC_NR_USEDPTRS_BinTreeNodes] =
            reinterpret_cast<char*>(m_MallocedBlocks.Delete(pNode));
    }
}

#endif
