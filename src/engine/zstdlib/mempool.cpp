#include "mempool.h"
#include "engine/system/module_arrays.h"

CMemPool::CMemPool()
    : m_pxPool(0), m_pAllocTable(0)
{
}

CMemPool::~CMemPool()
{
    DeInit();
}

inline void CMemPool::InitAllocTable()
{
    unsigned short* paiTable = GetAllocTable();
    for (int iTable = 0; iTable < m_iEntries; ++iTable)
        paiTable[iTable] = static_cast<unsigned short>(iTable);
}

void CMemPool::Init(int iBlockSize, int iEntries, int iAlign)
{
    m_iEntries = iEntries;
    int iPad = (iAlign - iBlockSize) & (iAlign - 1);
    m_iBlockSize = iBlockSize + iPad;
    int iTotalBlockSize = m_iBlockSize * iEntries;
    iTotalBlockSize += iTotalBlockSize & 1;
    m_iNumAlloc = 0;
    m_pxPool = new unsigned char[iTotalBlockSize + iEntries * sizeof(unsigned short)];
    m_pAllocTable = reinterpret_cast<unsigned short*>(static_cast<unsigned char*>(m_pxPool) + iTotalBlockSize);
    m_bOwnPool = true;
    InitAllocTable();
}

void CMemPool::Init(int iBlockSize, int iEntries, void* pPool, int iAlign)
{
    m_iEntries = iEntries;
    m_iNumAlloc = 0;
    int iPad = (iAlign - iBlockSize) & (iAlign - 1);
    m_iBlockSize = iBlockSize + iPad;
    m_pxPool = pPool;
    m_pAllocTable = new unsigned short[iEntries];
    m_bOwnPool = false;
    InitAllocTable();
}

void CMemPool::DeInit()
{
    if (m_bOwnPool)
    {
        if (m_pxPool)
            delete[] static_cast<unsigned char*>(m_pxPool);
    }
    else if (m_pAllocTable)
        delete[] m_pAllocTable;
    m_pxPool = 0;
}

void* CMemPool::Alloc()
{
    if (IsFull())
        return 0;
    int iEntry = GetAllocTable()[m_iNumAlloc++];
    return GetPtrFromBlockNum(iEntry);
}

void* CMemPool::Alloc(int& iBlock)
{
    if (IsFull())
    {
        iBlock = -1;
        return 0;
    }
    iBlock = GetAllocTable()[m_iNumAlloc++];
    return GetPtrFromBlockNum(iBlock);
}

void CMemPool::DeAlloc(void* pxBlock)
{
    DeAlloc(GetBlockNumFromPtr(pxBlock));
}
