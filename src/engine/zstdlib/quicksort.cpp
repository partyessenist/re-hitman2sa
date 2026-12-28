#include "quicksort.h"

static unsigned int uSeed = 39871946;

static inline int AdvanceSeed()
{
    unsigned int t = uSeed;
    int n = t & 31;
    // A wide right shift also defines the n == 0 case.
    unsigned int high = static_cast<unsigned int>(static_cast<unsigned __int64>(t) >> (32 - n));
    uSeed += ((t << n) | high) + 3;
    return static_cast<int>(uSeed & 0xffffff);
}

void __fastcall QuickSort(unsigned int* pSortBuffer, int iLeft, int iRight)
{
    int n = AdvanceSeed();
    int iL = iLeft;
    int iR = iRight;
    unsigned int uMid = pSortBuffer[iLeft + n % (iRight - iLeft + 1)];
    do
    {
        while (pSortBuffer[iL] < uMid)
            ++iL;
        while (pSortBuffer[iR] > uMid)
            --iR;
        if (iL <= iR)
        {
            unsigned int uTmp = pSortBuffer[iL];
            pSortBuffer[iL] = pSortBuffer[iR];
            pSortBuffer[iR] = uTmp;
            ++iL;
            --iR;
        }
    } while (iL <= iR);
    if (iLeft < iR)
        QuickSort(pSortBuffer, iLeft, iR);
    if (iL < iRight)
        QuickSort(pSortBuffer, iL, iRight);
}

void __fastcall QuickSort(unsigned int* pSortBuffer, unsigned int* pDataBuffer, int iLeft, int iRight)
{
    int n = AdvanceSeed();
    int iL = iLeft;
    int iR = iRight;
    unsigned int uMid = pSortBuffer[iLeft + n % (iRight - iLeft + 1)];
    do
    {
        while (pSortBuffer[iL] < uMid)
            ++iL;
        while (pSortBuffer[iR] > uMid)
            --iR;
        if (iL <= iR)
        {
            unsigned int uTmp = pSortBuffer[iL];
            pSortBuffer[iL] = pSortBuffer[iR];
            pSortBuffer[iR] = uTmp;
            uTmp = pDataBuffer[iL];
            pDataBuffer[iL] = pDataBuffer[iR];
            pDataBuffer[iR] = uTmp;
            ++iL;
            --iR;
        }
    } while (iL <= iR);
    if (iLeft < iR)
        QuickSort(pSortBuffer, pDataBuffer, iLeft, iR);
    if (iL < iRight)
        QuickSort(pSortBuffer, pDataBuffer, iL, iRight);
}
