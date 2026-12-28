#ifndef REH2_MEMPOOL_H
#define REH2_MEMPOOL_H

// PS2 mempool.cpp and quadtree.cpp. Windows has a one-byte ownership flag.
#pragma pack(push, 1)
class CMemPool
{
public:
    CMemPool();
    ~CMemPool();
    void Init(int iBlockSize, int iEntries, int iAlign);
    void Init(int iBlockSize, int iEntries, void* pPool, int iAlign);
    void DeInit();
    void* Alloc();
    void* Alloc(int& iBlock);
    void DeAlloc(void* pxBlock);
    void DeAlloc(int iBlock)
    {
        GetAllocTable()[--m_iNumAlloc] = static_cast<unsigned short>(iBlock);
    }

    bool IsFull() { return GetNumAlloc() == GetNumEntries(); }
    int GetNumAlloc() { return m_iNumAlloc; }
    int GetNumEntries() { return m_iEntries; }
    void* GetPtrFromBlockNum(int iBlock)
    {
        return static_cast<unsigned char*>(m_pxPool) + iBlock * m_iBlockSize;
    }

    int GetBlockNumFromPtr(void* pxBlock)
    {
        // Windows divides the byte distance as unsigned before returning the index.
        return (static_cast<unsigned char*>(pxBlock) - static_cast<unsigned char*>(m_pxPool)) /
               static_cast<unsigned int>(m_iBlockSize);
    }

private:
    unsigned short* GetAllocTable() { return m_pAllocTable; }
    void InitAllocTable();
    void* m_pxPool;
    unsigned short* m_pAllocTable;
    int m_iEntries;
    int m_iBlockSize;
    int m_iNumAlloc;
    bool m_bOwnPool;
};
#pragma pack(pop)

#endif
