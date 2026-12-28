#ifndef REH2_OFFSET_ALLOC_H
#define REH2_OFFSET_ALLOC_H

class REFTAB;

// PS2 reftab.cpp, FDR 1765, types 636 and 403.
class ZOffsetAlloc
{
public:
    ZOffsetAlloc(unsigned int lStartOffset, unsigned int lEndOffset, unsigned int lMaxNrAllocs);
    virtual ~ZOffsetAlloc();
    int GetFreeTotal();
    void GetFreeList(REFTAB* pFreeList);
    void Reset(unsigned int lStartOffset, unsigned int lEndOffset);
    int Alloc(unsigned int lSize, bool bLargeUseHigh);
    int AllocHi(unsigned int lSize);
    int AllocLow(unsigned int lSize);
    bool AllocAbsolute(unsigned int lOffset, unsigned int lSize);
    void Free(unsigned int lOffset, unsigned int lSize);
    bool CheckFree(unsigned int lOffset, unsigned int lSize);

protected:
    struct ZLink
    {
        unsigned int m_lOffset;
        unsigned int m_lSize;
    };

    void CopyLastToCurrent(ZLink* pLink);
    void AddFreeSpace(unsigned int lOffset, unsigned int lSize);

    ZLink* m_pLinks;
    unsigned int m_lNrLinks;
    unsigned int m_lMaxNrLinks;

private:
    enum Selection { BestFit, Highest, Lowest };
    int AllocateLink(unsigned int lSize, Selection mode);
};

#endif
