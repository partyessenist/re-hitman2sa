#ifndef REH2_ZMALLOCSIMPLE_H
#define REH2_ZMALLOCSIMPLE_H

// PS2 zmallocsimple.cpp, FDR 1757. Each block records its start,
// exclusive end and the address to release on destruction, if owned.
struct SFreeLink
{
    char* m_pFreeRam;
    unsigned int m_lFreeSize;
};

class ZMallocSimple
{
public:
    ZMallocSimple(char* pStartAddr, unsigned int lSize, unsigned int lMaxNrFreeLinks);
    ~ZMallocSimple();
    void AddFreeBlock(char* pRam, unsigned int lSize, char* pDeleteAddr);
    bool IsMallocSimple(char* pRam);
    bool CheckAllFreed();
    unsigned int GetFreeTotal();
    char* Alloc(unsigned int lSize);
    void Free(char* pRam);

    SFreeLink* AllocFreeLink();
    void FreeFreeLink(SFreeLink* pFreeLink);

    SFreeLink* m_pFreeLinks;
    unsigned int m_lMaxNrFreeLinks;
    unsigned int m_lNrFreeLinks;
    unsigned int m_lTotalSize;
    char* m_pMemBlockStartEnd[30];
    unsigned int m_lNrMemBlocks;
};

#endif
