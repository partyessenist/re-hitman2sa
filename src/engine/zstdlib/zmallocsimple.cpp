#include "zmallocsimple.h"
#include "engine/system/module_arrays.h"

inline SFreeLink* ZMallocSimple::AllocFreeLink()
{
    if (m_lNrFreeLinks < m_lMaxNrFreeLinks)
        return &m_pFreeLinks[m_lNrFreeLinks++];
    return 0;
}

inline void ZMallocSimple::FreeFreeLink(SFreeLink* pFreeLink)
{
    SFreeLink* pLastFreeLink = &m_pFreeLinks[--m_lNrFreeLinks];
    if (pFreeLink != pLastFreeLink)
        *pFreeLink = *pLastFreeLink;
}

inline void ZMallocSimple::AddFreeBlock(char* pRam, unsigned int lSize, char* pDeleteAddr)
{
    m_pMemBlockStartEnd[m_lNrMemBlocks * 3] = pRam;
    m_pMemBlockStartEnd[m_lNrMemBlocks * 3 + 1] = pRam + lSize;
    m_pMemBlockStartEnd[m_lNrMemBlocks * 3 + 2] = pDeleteAddr;
    ++m_lNrMemBlocks;
    m_lTotalSize += lSize;
    SFreeLink* pFreeLink = AllocFreeLink();
    if (pFreeLink)
    {
        pFreeLink->m_pFreeRam = pRam;
        pFreeLink->m_lFreeSize = lSize;
    }
}

ZMallocSimple::ZMallocSimple(char* pStartAddr, unsigned int lSize, unsigned int lMaxNrFreeLinks)
{
    m_lMaxNrFreeLinks = lMaxNrFreeLinks;
    m_lNrMemBlocks = 0;
    m_pFreeLinks = (SFreeLink*)pStartAddr;
    m_lNrFreeLinks = 0;
    m_lTotalSize = 0;
    AddFreeBlock(pStartAddr + sizeof(SFreeLink) * lMaxNrFreeLinks,
                 lSize - sizeof(SFreeLink) * lMaxNrFreeLinks, 0);
}

ZMallocSimple::~ZMallocSimple()
{
    for (unsigned int a = 0; a != m_lNrMemBlocks; ++a)
    {
        char* pDeleteAddr = m_pMemBlockStartEnd[a * 3 + 2];
        if (pDeleteAddr)
            delete[] pDeleteAddr;
    }
}

bool ZMallocSimple::IsMallocSimple(char* pRam)
{
    for (unsigned int a = 0; a != m_lNrMemBlocks; ++a)
        if (m_pMemBlockStartEnd[a * 3] <= pRam && pRam < m_pMemBlockStartEnd[a * 3 + 1])
            return true;
    return false;
}

inline unsigned int ZMallocSimple::GetFreeTotal()
{
    unsigned int lIsFree = 0;
    for (unsigned int a = 0; a != m_lNrFreeLinks; ++a)
        lIsFree += m_pFreeLinks[a].m_lFreeSize;
    return lIsFree;
}

bool ZMallocSimple::CheckAllFreed()
{
    unsigned int lIsFree = GetFreeTotal();
    if (lIsFree == m_lTotalSize)
        return true;
    return false;
}

char* ZMallocSimple::Alloc(unsigned int lSize)
{
    if (lSize)
    {
        lSize = (lSize + 7) & ~3U;
        SFreeLink* pBestFreeLink = 0;
        unsigned int lBestSizeDiff = ~0U;
        SFreeLink* pFreeLink = m_pFreeLinks;
        for (unsigned int lFreeLinkNr = 0; lFreeLinkNr < m_lNrFreeLinks; ++pFreeLink, ++lFreeLinkNr)
        {
            if (lSize > pFreeLink->m_lFreeSize)
                continue;
            unsigned int diff = pFreeLink->m_lFreeSize - lSize;
            if (diff < lBestSizeDiff)
            {
                pBestFreeLink = pFreeLink;
                lBestSizeDiff = diff;
                if (lBestSizeDiff < 8)
                    break;
            }
        }
        if (pBestFreeLink)
        {
            if (lBestSizeDiff < 8)
                lSize += lBestSizeDiff;
            char* pRam = pBestFreeLink->m_pFreeRam;
            *(unsigned int*)pRam = lSize;
            pBestFreeLink->m_pFreeRam += lSize;
            pBestFreeLink->m_lFreeSize -= lSize;
            if (!pBestFreeLink->m_lFreeSize)
                FreeFreeLink(pBestFreeLink);
            return pRam + sizeof(unsigned int);
        }
    }
    return 0;
}

void ZMallocSimple::Free(char* pRam)
{
    if (!pRam)
        return;
    pRam -= sizeof(unsigned int);
    unsigned int lSize = *(unsigned int*)pRam;
    SFreeLink* pLastNeighbour = 0;
    SFreeLink* pFreeLink = m_pFreeLinks;
    for (unsigned int lFreeLinkNr = 0; lFreeLinkNr < m_lNrFreeLinks; ++pFreeLink, ++lFreeLinkNr)
    {
        // Grow the adjacent link. A second match joins both neighbors,
        // so the link updated on the first pass can be released.
        if (pRam + lSize == pFreeLink->m_pFreeRam)
        {
            lSize += pFreeLink->m_lFreeSize;
            pFreeLink->m_pFreeRam = pRam;
            pFreeLink->m_lFreeSize = lSize;
            if (pLastNeighbour)
            {
                FreeFreeLink(pLastNeighbour);
                return;
            }
            pLastNeighbour = pFreeLink;
        }
        else if (pFreeLink->m_pFreeRam + pFreeLink->m_lFreeSize == pRam)
        {
            lSize += pFreeLink->m_lFreeSize;
            pRam = pFreeLink->m_pFreeRam;
            pFreeLink->m_lFreeSize = lSize;
            if (pLastNeighbour)
            {
                FreeFreeLink(pLastNeighbour);
                return;
            }
            pLastNeighbour = pFreeLink;
        }
    }
    if (!pLastNeighbour)
    {
        pFreeLink = AllocFreeLink();
        if (pFreeLink)
        {
            pFreeLink->m_pFreeRam = pRam;
            pFreeLink->m_lFreeSize = lSize;
        }
    }
}
