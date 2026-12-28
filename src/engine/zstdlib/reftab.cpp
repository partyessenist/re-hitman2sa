#include "engine/system/module_new.h"
#include "ccom.h"
#include "reftab.h"
#include "staticreftab.h"
#include "engine/system/module_debug.h"
#include "engine/system/uprintf.h"
#include "strreftab.h"
#include "AllocRef.h"
#include "offsetalloc.h"
#include "engine/system/sysinterface.h"
#include <string.h>
#include <stdlib.h>
#include <malloc.h>

int __cdecl QSortAlphaCompare(const void* first, const void* second);

REFTAB::REFTAB(int pPoolSize, int pUserData)
{
    if (pPoolSize < 1)
    {
        pPoolSize = 1;
    }
    int stride = pUserData + 1;
    BlkSize = pPoolSize * stride;
    EleCount = 0;
    EleSize = stride;
    m_lRefsPrBlk = pPoolSize;
    TabFirstPtr = 0;
    TabBlockPtr = 0;
}

REFTAB::~REFTAB()
{
    REFTAB::ClearThis();
}

static inline REF* BlockRefs(TabBlk* block)
{
    return reinterpret_cast<REF*>(block + 1);
}

REF* REFTAB::Add(REF Ref)
{
    if (!TabFirstPtr || TabBlockPtr->_Cou == BlkSize)
    {
        TabBlk* NewTabBlockPtr = NewBlock();
        NewTabBlockPtr->_Next = 0;
        if (!TabFirstPtr)
        {
            TabFirstPtr = NewTabBlockPtr;
            NewTabBlockPtr->_Prev = 0;
            NewTabBlockPtr = TabFirstPtr;
        }
        else
        {
            TabBlockPtr->_Next = NewTabBlockPtr;
            NewTabBlockPtr->_Prev = TabBlockPtr;
        }
        TabBlockPtr = NewTabBlockPtr;
        NewTabBlockPtr->_Cou = 0;
    }
    REF* result = BlockRefs(TabBlockPtr) + TabBlockPtr->_Cou;
    *result = Ref;
    TabBlockPtr->_Cou += EleSize;
    ++EleCount;
    return result + 1;
}

REF* REFTAB::AddUnique(REF Ref)
{
    REF* pRef = Find(Ref);
    if (pRef)
        return pRef + 1;
    return Add(Ref);
}

void REFTAB::Clear()
{
    REFTAB::ClearThis();
}

void REFTAB::ClearThis()
{
    TabBlk* CurTabBlkPtr = TabFirstPtr;
    while (CurTabBlkPtr)
    {
        TabBlk* entry = CurTabBlkPtr;
        CurTabBlkPtr = CurTabBlkPtr->_Next;
        DeleteBlock(entry);
    }
    EleCount = 0;
    TabFirstPtr = 0;
}

void REFTAB::DeleteBlock(TabBlk* pTabBlk)
{
    delete[] reinterpret_cast<char*>(pTabBlk);
}

TabBlk* REFTAB::NewBlock()
{
    return reinterpret_cast<TabBlk*>(new char[BlkSize * sizeof(REF) + sizeof(TabBlk)]);
}

int REFTAB::Count() const
{
    return EleCount;
}

unsigned int REFTAB::Size()
{
    return EleSize;
}

unsigned int REFTAB::PoolSize()
{
    return m_lRefsPrBlk;
}

void REFTAB::DelRefPtr(REF* RefPtr)
{
    if (!this)
        return;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* pRef;
    while ((pRef = RunNxtRefPtr(&RRun)) != 0)
    {
        if (pRef == RefPtr)
        {
            RunDelRef(&RRun);
            break;
        }
    }
}

int REFTAB::Exists(REF RemRef)
{
    if (!this)
        return false;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF Ref = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        if (Ref == RemRef)
            return true;
        Ref = RunNxtRef(&RRun);
    }
    return false;
}

int REFTAB::Exists(REF* RemRef)
{
    if (!this)
        return false;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* pRef;
    while ((pRef = RunNxtRefPtr(&RRun)) != 0)
        if (pRef == RemRef)
            return true;
    return false;
}

REF* REFTAB::Find(REF RemRef)
{
    if (!this)
        return 0;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* RefPtr;
    while ((RefPtr = RunNxtRefPtr(&RRun)) != 0)
        if (*RefPtr == RemRef)
            return RefPtr;
    return 0;
}

// lRefNo becomes the index within the returned block.
static inline TabBlk* FindRefBlock(const REFTAB* table, int& lRefNo)
{
    int lRefsPrBlk = table->GetRefsPrBlk();
    TabBlk* pCurTabBlk = table->TabFirstPtr;
    while (lRefNo >= lRefsPrBlk)
    {
        pCurTabBlk = pCurTabBlk->_Next;
        lRefNo -= lRefsPrBlk;
    }
    return pCurTabBlk;
}

REF REFTAB::GetRefNr(int lRefNo)
{
    if (lRefNo >= EleCount)
        return 0;
    TabBlk* pCurTabBlk = FindRefBlock(this, lRefNo);
    return BlockRefs(pCurTabBlk)[lRefNo * EleSize];
}

REF* REFTAB::GetRefPtrNr(int lRefNo)
{
    if (lRefNo >= EleCount)
        return 0;
    TabBlk* pCurTabBlk = FindRefBlock(this, lRefNo);
    return BlockRefs(pCurTabBlk) + lRefNo * EleSize;
}

void REFTAB::Remove(REF RemRef)
{
    if (!RemoveIfExists(RemRef))
        REH2_UPRINTF("WARNING: unable to remove REF %d\n", RemRef);
}

bool REFTAB::RemoveIfExists(REF RemRef)
{
    if (!this)
        return false;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF Ref = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        if (Ref == RemRef)
        {
            RunDelRef(&RRun);
            return true;
        }
        Ref = RunNxtRef(&RRun);
    }
    return false;
}

void REFTAB::RunInitNxtRef(RefRun* RRun)
{
    RRun->_RunCou = 0;
    RRun->_RunDir = 1;
    RRun->_RunPtr = TabFirstPtr;
    m_lRefsPrBlk &= 0x7fffffff;
}

void REFTAB::RunInitPrevRef(RefRun* RRun)
{
    RRun->_RunDir = -1;
    RRun->_RunPtr = TabBlockPtr;
    if (TabBlockPtr)
        RRun->_RunCou = TabBlockPtr->_Cou;
    m_lRefsPrBlk &= 0x7fffffff;
}

REF REFTAB::RunNxtRef(RefRun* RRun)
{
    REF* RefPtr = RunNxtRefPtr(RRun);
    if (!RefPtr)
        return 0;
    return *RefPtr;
}

REF* REFTAB::RunNxtRefPtr(RefRun* RRun)
{
    if (RRun->_RunCou == BlkSize)
    {
        RRun->_RunCou = 0;
        RRun->_RunPtr = RRun->_RunPtr->_Next;
    }
    TabBlk* block = RRun->_RunPtr;
    if (!block)
        return 0;
    if (RRun->_RunCou == TabBlockPtr->_Cou && !block->_Next)
    {
        RRun->_RunPtr = 0;
        return 0;
    }
    REF* RefPtr = BlockRefs(block) + RRun->_RunCou;
    RRun->_RunCou += EleSize;
    return RefPtr;
}

REF REFTAB::RunPrevRef(RefRun* RRun)
{
    REF* RefPtr = RunPrevRefPtr(RRun);
    if (!RefPtr)
        return 0;
    return *RefPtr;
}

REF* REFTAB::RunPrevRefPtr(RefRun* RRun)
{
    if (!RRun->_RunPtr)
        return 0;
    RRun->_RunCou -= EleSize;
    if (RRun->_RunCou < 0)
    {
        RRun->_RunPtr = RRun->_RunPtr->_Prev;
        if (!RRun->_RunPtr)
            return 0;
        RRun->_RunCou = BlkSize - EleSize;
    }
    return BlockRefs(RRun->_RunPtr) + RRun->_RunCou;
}

void REFTAB::RunDelRef(RefRun* RRun)
{
    --EleCount;
    TabBlockPtr->_Cou -= EleSize;
    if (RRun->_RunDir > 0)
    {
        RRun->_RunCou -= EleSize;
        if (static_cast<int>(RRun->_RunCou) < 0)
        {
            RRun->_RunCou = BlkSize - EleSize;
            RRun->_RunPtr = RRun->_RunPtr->_Prev;
        }
    }
    if (EleCount)
    {
        void* LastPtr = BlockRefs(TabBlockPtr) + TabBlockPtr->_Cou;
        void* CurPtr = BlockRefs(RRun->_RunPtr) + RRun->_RunCou;
        unsigned int size = EleSize * 4;
        if (LastPtr != CurPtr)
            memcpy(CurPtr, LastPtr, size);
        else
            memset(LastPtr, 0x55, size);
    }
    TabBlk* block = TabBlockPtr;
    if (!block->_Cou)
    {
        TabBlockPtr = block->_Prev;
        if (TabBlockPtr)
        {
            if (block == RRun->_RunPtr)
            {
                RRun->_RunPtr = TabBlockPtr;
                RRun->_RunCou = BlkSize;
            }
            TabBlockPtr->_Next = 0;
        }
        else
        {
            TabFirstPtr = 0;
            RRun->_RunPtr = 0;
            if (EleCount)
                g_pSysCom->MKeyExit("RefPik\n");
        }
        DeleteBlock(block);
    }
}

REF* REFTAB::RunToRefPtr(RefRun* RRun)
{
    return BlockRefs(RRun->_RunPtr) + RRun->_RunCou;
}

void REFTAB::PrintStatus()
{
    char* buf = new char[256];
    TabBlk* CurTabBlkPtr = TabFirstPtr;
    int count = 0;
    while (CurTabBlkPtr)
    {
        ++count;
        CurTabBlkPtr = CurTabBlkPtr->_Next;
    }
    REH2_UPRINTF("REFTAB::PrintStatus Nr %d\n", count);
    CurTabBlkPtr = TabFirstPtr;
    while (CurTabBlkPtr)
    {
        char* bufptr = buf;
        REF* pRef = BlockRefs(CurTabBlkPtr);
        for (unsigned int a = 0; a != CurTabBlkPtr->_Cou; ++a)
        {
            ltoa(*pRef, bufptr, 10);
            bufptr += strlen(bufptr);
            pRef += EleSize;
        }
        if (CurTabBlkPtr->_Cou)
            bufptr[-1] = 0;
        REH2_UPRINTF("RefBlk %d -> %s\n", CurTabBlkPtr->_Cou, buf);
        CurTabBlkPtr = CurTabBlkPtr->_Next;
    }
    delete[] buf;
}

REFTAB32::REFTAB32()
    : REFTAB(32, 0)
{
}

// SLUS reftab.cpp 0x3D04B0 and 0x3D04F0. The sized constructor
// breaks unconditionally after base initialization on both platforms.
inline REFTAB32::REFTAB32(int pPoolSize, int pUserData)
    : REFTAB(pPoolSize, pUserData)
{
    ModuleDebugBreak();
}

REFTAB32::~REFTAB32()
{
    ClearThis();
}

void REFTAB32::DeleteBlock(TabBlk* pTabBlk)
{
    if (pTabBlk != reinterpret_cast<TabBlk*>(m_FirstTab))
        REFTAB::DeleteBlock(pTabBlk);
}

TabBlk* REFTAB32::NewBlock()
{
    if (!TabFirstPtr)
        return reinterpret_cast<TabBlk*>(m_FirstTab);
    TabBlk* pTabBlk = REFTAB::NewBlock();
    memset(pTabBlk, 0x22, BlkSize * 4 + sizeof(TabBlk));
    return pTabBlk;
}

STATICREFTAB::STATICREFTAB(int RefsPrBlk, int Exsize)
    : REFTAB(RefsPrBlk, Exsize + 1)
{
    m_pFreeStack = new REFTAB(GetRefsPrBlk(), 0);
}

STATICREFTAB::~STATICREFTAB()
{
    delete m_pFreeStack;
}

REF* STATICREFTAB::Add(REF Ref)
{
    // The final word of each entry points back to its owning block.
    ++EleCount;
    if (!m_pFreeStack->Count())
    {
        TabBlk* NewTabBlockPtr = NewBlock();
        NewTabBlockPtr->_Prev = 0;
        NewTabBlockPtr->_Next = TabFirstPtr;
        NewTabBlockPtr->_Cou = 0;
        if (TabFirstPtr)
            TabFirstPtr->_Prev = NewTabBlockPtr;
        TabFirstPtr = NewTabBlockPtr;
        REF* pRef = BlockRefs(NewTabBlockPtr);
        int lRefsPrBlk = GetRefsPrBlk();
        for (int a = 0; a != lRefsPrBlk; ++a)
        {
            m_pFreeStack->Add(reinterpret_cast<unsigned int>(pRef));
            pRef[EleSize - 1] = reinterpret_cast<unsigned int>(NewTabBlockPtr);
            pRef += EleSize;
        }
    }
    // A block supplies at least one entry when the free stack was empty.
    REF* pRef;
    RefRun RRun;
    if (m_pFreeStack)
    {
        m_pFreeStack->RunInitNxtRef(&RRun);
        REF Ref1 = m_pFreeStack->RunNxtRef(&RRun);
        if (RRun._RunPtr)
        {
            pRef = reinterpret_cast<REF*>(Ref1);
            m_pFreeStack->RunDelRef(&RRun);
        }
    }
    TabBlk* pTab = reinterpret_cast<TabBlk*>(pRef[EleSize - 1]);
    ++pTab->_Cou;
    *pRef = Ref;
    return pRef + 1;
}

// AddUnique and the unsupported accessors below break on both platforms.
REF* STATICREFTAB::AddUnique(REF Ref)
{
    ModuleDebugBreak();
    return 0;
}

void STATICREFTAB::Clear()
{
    STATICREFTAB::ClearThis();
    REFTAB::ClearThis();
}

void STATICREFTAB::ClearThis()
{
    if (m_pFreeStack)
    {
        delete m_pFreeStack;
        m_pFreeStack = 0;
    }
}

int STATICREFTAB::Count() const
{
    return EleCount;
}

void STATICREFTAB::DelRefPtr(REF* pRef)
{
    --EleCount;
    TabBlk* pTab = reinterpret_cast<TabBlk*>(pRef[EleSize - 1]);
    if (--pTab->_Cou == 0)
    {
        if (pTab->_Prev)
            pTab->_Prev->_Next = pTab->_Next;
        else
            TabFirstPtr = pTab->_Next;
        if (pTab->_Next)
            pTab->_Next->_Prev = pTab->_Prev;
        if (m_pFreeStack)
        {
            RefRun RRun;
            m_pFreeStack->RunInitNxtRef(&RRun);
            unsigned int Ref = m_pFreeStack->RunNxtRef(&RRun);
            while (RRun._RunPtr)
            {
                if (reinterpret_cast<unsigned int*>(Ref)[EleSize - 1] == reinterpret_cast<unsigned int>(pTab))
                    m_pFreeStack->RunDelRef(&RRun);
                Ref = m_pFreeStack->RunNxtRef(&RRun);
            }
        }
        DeleteBlock(pTab);
    }
    else
        m_pFreeStack->Add(reinterpret_cast<unsigned int>(pRef));
}

int STATICREFTAB::Exists(REF Ref)
{
    ModuleDebugBreak();
    return 0;
}

REF* STATICREFTAB::Find(REF Ref)
{
    ModuleDebugBreak();
    return 0;
}

REF STATICREFTAB::GetRefNr(int lRefNo)
{
    ModuleDebugBreak();
    return 0;
}

REF* STATICREFTAB::GetRefPtrNr(int lRefNo)
{
    ModuleDebugBreak();
    return 0;
}

void STATICREFTAB::PrintStatus()
{
    ModuleDebugBreak();
}

void STATICREFTAB::Remove(REF Ref)
{
    ModuleDebugBreak();
}

bool STATICREFTAB::RemoveIfExists(REF Ref)
{
    ModuleDebugBreak();
    return false;
}

void STATICREFTAB::RunDelRef(RefRun* RRun)
{
    ModuleDebugBreak();
}

void STATICREFTAB::RunInitNxtRef(RefRun* RRun)
{
    ModuleDebugBreak();
}

void STATICREFTAB::RunInitPrevRef(RefRun* RRun)
{
    ModuleDebugBreak();
}

REF STATICREFTAB::RunNxtRef(RefRun* RRun)
{
    ModuleDebugBreak();
    return 0;
}

REF* STATICREFTAB::RunNxtRefPtr(RefRun* RRun)
{
    ModuleDebugBreak();
    return 0;
}

REF STATICREFTAB::RunPrevRef(RefRun* RRun)
{
    ModuleDebugBreak();
    return 0;
}

REF* STATICREFTAB::RunPrevRefPtr(RefRun* RRun)
{
    ModuleDebugBreak();
    return 0;
}

struct PRTZSort
{
    PRTZSort* _Nxt;
    unsigned int* _RefPtr;
};

PRIOREFTAB::PRIOREFTAB(int RefsPrBlk, int Exsize)
    : REFTAB(RefsPrBlk, Exsize + 1)
{
    HiPrio = LoPrio = 0;
}

PRIOREFTAB::~PRIOREFTAB()
{
}

void PRIOREFTAB::PrintStatus()
{
    if (!this)
        return;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* RefPtr = RunNxtRefPtr(&RRun);
    while (RefPtr)
    {
        REH2_UPRINTF("Ref %x %d\n", *RefPtr, RefPtr[EleSize - 1]);
        RefPtr = RunNxtRefPtr(&RRun);
    }
}

void PRIOREFTAB::Sort()
{
    int PrioSpan = HiPrio - LoPrio + 1;
    PRTZSort* SortStackSt = new PRTZSort[EleCount];
    PRTZSort* SortStack = SortStackSt + EleCount;
    PRTZSort** ZTabPtr = new PRTZSort*[PrioSpan];
    memset(ZTabPtr, 0, PrioSpan * sizeof(PRTZSort*));
    RefRun RRun;
    // Reverse iteration and insertion at the bucket head preserve tie order.
    RunInitPrevRef(&RRun);
    unsigned int* RefPtr;
    while ((RefPtr = RunPrevRefPtr(&RRun)) != 0)
    {
        int index = RefPtr[EleSize - 1] - LoPrio;
        --SortStack;
        SortStack->_Nxt = ZTabPtr[index];
        SortStack->_RefPtr = RefPtr;
        ZTabPtr[index] = SortStack;
    }
    if (SortStack != SortStackSt)
        g_pSysCom->MKeyExit("MERE NEDTUR\n");

    REFTAB* sorted = new REFTAB(GetRefsPrBlk(), EleSize - 1);
    int CpySize = (EleSize - 1) * sizeof(unsigned int);
    for (int a = 0; a != PrioSpan; ++a)
    {
        for (PRTZSort* PRTZSortPtr = ZTabPtr[a]; PRTZSortPtr; PRTZSortPtr = PRTZSortPtr->_Nxt)
        {
            REF* entry = sorted->Add(*PRTZSortPtr->_RefPtr);
            memcpy(entry, PRTZSortPtr->_RefPtr + 1, CpySize);
        }
    }
    if (EleCount != sorted->Count())
        g_pSysCom->MKeyExit("NEDTUR\n");
    unsigned int count = EleCount;
    Clear();
    EleCount = count;
    // Transfer the blocks so destroying the temporary table leaves them live.
    TabFirstPtr = sorted->TabFirstPtr;
    TabBlockPtr = sorted->TabBlockPtr;
    sorted->TabFirstPtr = 0;
    delete sorted;
    delete[] SortStackSt;
    delete[] ZTabPtr;
}

void PRIOREFTAB::AddPrio(unsigned int Ref, int Prio)
{
    if (EleCount)
    {
        if (HiPrio < Prio)
            HiPrio = Prio;
        if (LoPrio > Prio)
            LoPrio = Prio;
    }
    else
        LoPrio = HiPrio = Prio;
    unsigned int* entry = REFTAB::Add(Ref);
    entry[EleSize - 2] = Prio;
}

inline EQUREFTAB::EQUREFTAB(int RefsPrBlk, int Exsize)
    : REFTAB(RefsPrBlk, Exsize + 1)
{
}

inline EQUREFTAB::~EQUREFTAB()
{
}

inline void EQUREFTAB::PrintStatus()
{
    if (!this)
        return;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* RefPtr = RunNxtRefPtr(&RRun);
    while (RefPtr)
    {
        REH2_UPRINTF("Ref %x %d\n", *RefPtr, RefPtr[EleSize - 1]);
        RefPtr = RunNxtRefPtr(&RRun);
    }
}

inline REF* EQUREFTAB::FindEqu(int CheckNr)
{
    if (this)
    {
        RefRun RRun;
        RunInitNxtRef(&RRun);
        REF* RefPtr;
        while ((RefPtr = RunNxtRefPtr(&RRun)) != 0)
        {
            int Nr = RefPtr[EleSize - 1];
            if (Nr != -1 && CheckNr == Nr)
                return RefPtr;
        }
    }
    return 0;
}

inline void EQUREFTAB::AddEqu(REF Ref, int UniqueNr)
{
    REFTAB::Add(Ref)[EleSize - 2] = UniqueNr;
}

LINKREFTAB::LINKREFTAB(int RefsPrBlk, int Exsize)
    : REFTAB(RefsPrBlk, Exsize + 2)
{
    FreeStack = 0;
    First = 0;
    Last = 0;
}

LINKREFTAB::~LINKREFTAB()
{
    delete FreeStack;
    FreeStack = 0;
    First = 0;
    Last = 0;
}

REF LINKREFTAB::GetRefNr(int lRefNo)
{
    RefRun RRun;
    if (this != 0)
    {
        RunInitNxtRef(&RRun);
        REF Ref = RunNxtRef(&RRun);
        while (RRun._RunPtr != 0)
        {
            if (lRefNo-- == 0)
            {
                return Ref;
            }
            Ref = RunNxtRef(&RRun);
        }
    }
    return 0;
}

REF* LINKREFTAB::GetRefPtrNr(int lRefNo)
{
    RefRun RRun;
    if (this != 0)
    {
        RunInitNxtRef(&RRun);
        REF* pRef = RunNxtRefPtr(&RRun);
        while (pRef != 0)
        {
            if (lRefNo-- == 0)
                return pRef;
            pRef = RunNxtRefPtr(&RRun);
        }
    }
    return 0;
}

int LINKREFTAB::Count() const
{
    if (!FreeStack)
        return EleCount;
    return EleCount - FreeStack->Count();
}

void LINKREFTAB::Clear()
{
    LINKREFTAB::ClearThis();
    REFTAB::ClearThis();
}

void LINKREFTAB::ClearThis()
{
    delete FreeStack;
    FreeStack = 0;
    First = 0;
    Last = 0;
}

// Each entry ends with a PrevNext pair. The free stack stores pointers
// to those links. AllocateSlot returns the reference, insertion its payload.
// The shared helper names here are provisional.
inline REF* LINKREFTAB::AllocateSlot(REF Ref)
{
    REF* pRef;
    // Both deletion paths push immediately. The last pop deletes FreeStack,
    // so a live stack always yields an entry here.
    if (FreeStack != 0)
    {
        RefRun RRun;
        FreeStack->RunInitNxtRef(&RRun);
        REF FreeRef = FreeStack->RunNxtRef(&RRun);
        if (RRun._RunPtr != 0)
        {
            pRef = reinterpret_cast<REF*>(FreeRef) - (EleSize - 2);
            FreeStack->RunDelRef(&RRun);
        }
        *pRef = Ref;
        if (FreeStack->Count() == 0)
        {
            delete FreeStack;
            FreeStack = 0;
        }
    }
    else
    {
        pRef = REFTAB::Add(Ref) - 1;
    }
    return pRef;
}

static inline void Append(PrevNext*& first, PrevNext*& last, PrevNext* entry)
{
    entry->Prev = last;
    entry->Next = 0;
    if (last)
        last->Next = entry;
    else
        first = entry;
    last = entry;
}

static inline PrevNext* InitLink(REF* pRef, int eleSize)
{
    PrevNext* entry = reinterpret_cast<PrevNext*>(pRef + eleSize - 2);
    entry->Prev = 0;
    entry->Next = 0;
    return entry;
}

REF* LINKREFTAB::InsertBefore(REF* pBeforeRef, REF Ref)
{
    REF* pRef = AllocateSlot(Ref);
    PrevNext* PNPtr = InitLink(pRef, EleSize);
    PrevNext* pBeforePN = reinterpret_cast<PrevNext*>(pBeforeRef + EleSize - 2);
    if (pBeforePN != 0)
    {
        PrevNext* previous = pBeforePN->Prev;
        PNPtr->Prev = previous;
        PNPtr->Next = pBeforePN;
        if (previous)
            previous->Next = PNPtr;
        else
            First = PNPtr;
        pBeforePN->Prev = PNPtr;
        return pRef + 1;
    }
    Append(First, Last, PNPtr);
    return pRef + 1;
}

REF* LINKREFTAB::Add(REF Ref)
{
    REF* pRef = AllocateSlot(Ref);
    PrevNext* PNPtr = InitLink(pRef, EleSize);
    Append(First, Last, PNPtr);
    return pRef + 1;
}

REF* LINKREFTAB::AddEnd(REF Ref)
{
    return Add(Ref);
}

REF* LINKREFTAB::AddStart(REF Ref)
{
    REF* pRef = AllocateSlot(Ref);
    PrevNext* PNPtr = InitLink(pRef, EleSize);
    PNPtr->Next = First;
    PNPtr->Prev = 0;
    if (First)
        First->Prev = PNPtr;
    else
        Last = PNPtr;
    First = PNPtr;
    return pRef + 1;
}

static inline REF* RefFromLink(PrevNext* PNPtr, int eleSize)
{
    if (!PNPtr)
        return 0;
    return reinterpret_cast<REF*>(PNPtr) - (eleSize - 2);
}

REF* LINKREFTAB::GetPrevRefPtr(REF* pRef)
{
    PrevNext* PNPtr = reinterpret_cast<PrevNext*>(pRef + EleSize - 2);
    return RefFromLink(PNPtr->Prev, EleSize);
}

REF* LINKREFTAB::GetNextRefPtr(REF* pRef)
{
    PrevNext* PNPtr = reinterpret_cast<PrevNext*>(pRef + EleSize - 2);
    return RefFromLink(PNPtr->Next, EleSize);
}

void LINKREFTAB::RunInitNxtRef(RefRun* RRun)
{
    RRun->_RunCou = 1;
    RRun->link = 0;
    m_lRefsPrBlk &= 0x7fffffff;
}

void LINKREFTAB::RunInitPrevRef(RefRun* RRun)
{
    RRun->_RunCou = -1;
    RRun->link = 0;
    m_lRefsPrBlk &= 0x7fffffff;
}

REF* LINKREFTAB::RunNxtRefPtr(RefRun* RRun)
{
    if (RRun->link == 0)
        RRun->link = First;
    else
        RRun->link = RRun->link->Next;
    return RefFromLink(RRun->link, EleSize);
}

REF* LINKREFTAB::RunPrevRefPtr(RefRun* RRun)
{
    if (RRun->link == 0)
        RRun->link = Last;
    else
        RRun->link = RRun->link->Prev;
    return RefFromLink(RRun->link, EleSize);
}

static inline void Unlink(PrevNext*& first, PrevNext*& last, PrevNext* entry)
{
    if (entry->Prev)
        entry->Prev->Next = entry->Next;
    else
        first = entry->Next;
    if (entry->Next)
        entry->Next->Prev = entry->Prev;
    else
        last = entry->Prev;
    entry->Next = 0;
    entry->Prev = 0;
}

void LINKREFTAB::DelRefPtr(REF* RefPtr)
{
    PrevNext* PNPtr = reinterpret_cast<PrevNext*>(RefPtr + EleSize - 2);
    if (!FreeStack)
        FreeStack = new REFTAB(8, 0);
    FreeStack->Add(reinterpret_cast<REF>(PNPtr));
    Unlink(First, Last, PNPtr);
}

void LINKREFTAB::RunDelRef(RefRun* RRun)
{
    PrevNext* PNPtr = RRun->link;
    if (PNPtr == 0)
    {
        g_pSysCom->MKeyExit("Dit Svin\n");
    }
    if (!FreeStack)
        FreeStack = new REFTAB(8, 0);
    FreeStack->Add(reinterpret_cast<REF>(PNPtr));
    if (static_cast<int>(RRun->_RunCou) > 0)
    {
        RRun->link = PNPtr->Prev;
    }
    else
    {
        RRun->link = PNPtr->Next;
    }
    Unlink(First, Last, PNPtr);
}

REF* LINKREFTAB::RunToRefPtr(RefRun* RRun)
{
    return RefFromLink(RRun->link, EleSize);
}

void LINKREFTAB::PrintStatus()
{
    REH2_UPRINTF("Nr Ele %d NrLinks %d\n", EleCount, Count());
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF Ref = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        REH2_UPRINTF("Ref %d\n", Ref);
        Ref = RunNxtRef(&RRun);
    }
}

LINKSORTREFTAB::LINKSORTREFTAB(int RefsPrBlk, int Exsize)
    : LINKREFTAB(RefsPrBlk, Exsize + 1)
{
    m_pLastAddSort = 0;
}

LINKSORTREFTAB::~LINKSORTREFTAB()
{
}

void LINKSORTREFTAB::DelRefPtr(REF* RefPtr)
{
    if (m_pLastAddSort == RefPtr)
        m_pLastAddSort = 0;
    LINKREFTAB::DelRefPtr(RefPtr);
}

void LINKSORTREFTAB::RunDelRef(RefRun* RRun)
{
    if (m_pLastAddSort == RunToRefPtr(RRun))
        m_pLastAddSort = 0;
    LINKREFTAB::RunDelRef(RRun);
}

// The single sort key directly precedes the PrevNext pair.
static inline float& SortKey(REF* pRef, int eleSize)
{
    return *reinterpret_cast<float*>(pRef + eleSize - 3);
}

static inline REF* SetLastAddSort(REF*& lastAdd, int eleSize, REF* result, float fSortNr)
{
    SortKey(result - 1, eleSize) = fSortNr;
    lastAdd = result - 1;
    return result;
}

REF* LINKSORTREFTAB::AddSort(REF Ref, float fSortNr, int lBeforeAfter)
{
    REF* pRef = m_pLastAddSort;
    if (pRef)
    {
        while (pRef && fSortNr < SortKey(pRef, EleSize))
            pRef = GetPrevRefPtr(pRef);
        if (lBeforeAfter == 1)
        {
            while (pRef && fSortNr <= SortKey(pRef, EleSize))
                pRef = GetPrevRefPtr(pRef);
        }
        if (!pRef)
            return SetLastAddSort(m_pLastAddSort, EleSize, AddStart(Ref), fSortNr);
    }
    else if (First)
        pRef = RefFromLink(First, EleSize);

    while (pRef && SortKey(pRef, EleSize) < fSortNr)
        pRef = GetNextRefPtr(pRef);
    if (lBeforeAfter == 2)
    {
        while (pRef && SortKey(pRef, EleSize) <= fSortNr)
            pRef = GetNextRefPtr(pRef);
    }
    if (!pRef)
        return SetLastAddSort(m_pLastAddSort, EleSize, AddEnd(Ref), fSortNr);
    return SetLastAddSort(m_pLastAddSort, EleSize, InsertBefore(pRef, Ref), fSortNr);
}

float LINKSORTREFTAB::GetSort(REF* pRef)
{
    return SortKey(pRef, EleSize);
}

// Both sorted tables copy four fewer words than the entry stride.
static inline void MoveSortedEntry(REFTAB* table, int eleSize, REF* pNewRef, REF* pRef)
{
    memcpy(pNewRef, pRef, (eleSize - 4) * sizeof(REF));
    table->DelRefPtr(pRef);
}

void LINKSORTREFTAB::SetSortNr(REF* pRef, float fSortNr)
{
    REF* pNewRef = AddSort(*pRef, fSortNr, 0) - 1;
    MoveSortedEntry(this, EleSize, pNewRef, pRef);
}

void LINKSORTREFTAB::Clear()
{
    m_pLastAddSort = 0;
    LINKREFTAB::Clear();
}

void LINKSORTREFTAB::ClearThis()
{
    m_pLastAddSort = 0;
}

void LINKSORTREFTAB::PrintStatus()
{
    if (!this)
        return;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* RefPtr;
    while ((RefPtr = RunNxtRefPtr(&RRun)) != 0)
    {
        float sort = SortKey(RefPtr, EleSize);
        REH2_UPRINTF("Ref %x Sort Value %f", *RefPtr, sort);
    }
}

LINKSORTTIMEPRIOREFTAB::LINKSORTTIMEPRIOREFTAB(int RefsPrBlk, int Exsize)
    : LINKREFTAB(RefsPrBlk, Exsize + 2)
{
}

LINKSORTTIMEPRIOREFTAB::~LINKSORTTIMEPRIOREFTAB()
{
}

// The two key words immediately precede the PrevNext pair.
static inline LinkSortTimePrioStruct* TimePrioKey(REF* pRef, int eleSize)
{
    return reinterpret_cast<LinkSortTimePrioStruct*>(pRef + eleSize - 4);
}

static inline REF* SetTimePrioKey(REF* pRef, int eleSize, float fTime, float fPrio)
{
    LinkSortTimePrioStruct* p = TimePrioKey(pRef, eleSize);
    p->fTime = fTime;
    p->fPrio = fPrio;
    return pRef + 1;
}

REF* LINKSORTTIMEPRIOREFTAB::AddSort(REF Ref, float fTime, float fPrio)
{
    REF* pRef;
    if (this)
    {
        RefRun RRun;
        RunInitNxtRef(&RRun);
        while ((pRef = RunNxtRefPtr(&RRun)) != 0)
        {
            LinkSortTimePrioStruct* p = TimePrioKey(pRef, EleSize);
            if (fTime <= p->fTime && (fTime != p->fTime || p->fPrio <= fPrio))
            {
                pRef = InsertBefore(pRef, Ref) - 1;
                return SetTimePrioKey(pRef, EleSize, fTime, fPrio);
            }
        }
    }
    pRef = Add(Ref) - 1;
    return SetTimePrioKey(pRef, EleSize, fTime, fPrio);
}

void LINKSORTTIMEPRIOREFTAB::SetTimeAndPrio(REF* pRef, float fTime, float fPrio)
{
    REF* pNewRef = AddSort(*pRef, fTime, fPrio) - 1;
    MoveSortedEntry(this, EleSize, pNewRef, pRef);
}

void LINKSORTTIMEPRIOREFTAB::SetTime(REF* pRef, float fTime)
{
    SetTimeAndPrio(pRef, fTime, TimePrioKey(pRef, EleSize)->fPrio);
}

void LINKSORTTIMEPRIOREFTAB::SetPrio(REF* pRef, float fPrio)
{
    LinkSortTimePrioStruct* p = TimePrioKey(pRef, EleSize);
    SetTimeAndPrio(pRef, p->fTime, fPrio);
}

LinkSortTimePrioStruct* LINKSORTTIMEPRIOREFTAB::GetSort(REF* pRef)
{
    return TimePrioKey(pRef, EleSize);
}

STRREFTAB::STRREFTAB(int RefsPrBlk, int Exsize)
    : REFTAB(RefsPrBlk, Exsize)
{
}

STRREFTAB::~STRREFTAB()
{
    ClearThis();
}

void STRREFTAB::Clear()
{
    ClearThis();
    REFTAB::ClearThis();
}

void STRREFTAB::ClearThis()
{
    if (!this)
        return;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF Ref = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        delete[] reinterpret_cast<char*>(Ref);
        Ref = RunNxtRef(&RRun);
    }
}

REF* STRREFTAB::AddAlways(const char* Str)
{
    int slen = strlen(Str) + 1;
    char* StrPtr = new char[slen];
    strcpy(StrPtr, Str);
    return REFTAB::Add(reinterpret_cast<REF>(StrPtr));
}

REF* STRREFTAB::AddStr(const char* Str)
{
    if (!Exists(Str))
        return AddAlways(Str);
    return 0;
}

void STRREFTAB::RemoveStr(const char* Str)
{
    if (this)
    {
        RefRun RRun;
        RunInitNxtRef(&RRun);
        REF Ref = RunNxtRef(&RRun);
        while (RRun._RunPtr)
        {
            if (stricmp(reinterpret_cast<const char*>(Ref), Str) == 0)
            {
                RunDelRef(&RRun);
                return;
            }
            Ref = RunNxtRef(&RRun);
        }
    }
    REH2_UPRINTF("WARNING: unable to remove string %s\n", Str);
}

REF* STRREFTAB::FindStr(const char* Str)
{
    if (!this)
        return 0;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF* pRef = RunNxtRefPtr(&RRun);
    while (pRef)
    {
        if (stricmp(reinterpret_cast<const char*>(*pRef), Str) == 0)
            return pRef;
        pRef = RunNxtRefPtr(&RRun);
    }
    return 0;
}

void STRREFTAB::RunDelRef(RefRun* RRun)
{
    REF Ref;
    if (RRun->_RunDir > 0)
    {
        int RunCou = RRun->_RunCou - EleSize;
        TabBlk* RunPtr = RRun->_RunPtr;
        if (RunCou < 0)
        {
            RunPtr = RunPtr->_Prev;
            RunCou = BlkSize - EleSize;
        }
        Ref = BlockRefs(RunPtr)[RunCou];
    }
    else
        Ref = *RunToRefPtr(RRun);
    delete[] reinterpret_cast<char*>(Ref);
    REFTAB::RunDelRef(RRun);
}

bool STRREFTAB::Exists(const char* Str)
{
    if (!this)
        return false;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF Ref = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        if (stricmp(reinterpret_cast<const char*>(Ref), Str) == 0)
            return true;
        Ref = RunNxtRef(&RRun);
    }
    return false;
}

void STRREFTAB::PrintStatus()
{
    if (!this)
        return;
    RefRun RRun;
    RunInitNxtRef(&RRun);
    REF Ref = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        REH2_UPRINTF("String %s\n", reinterpret_cast<const char*>(Ref));
        Ref = RunNxtRef(&RRun);
    }
}

void STRREFTAB::Sort()
{
    const char** pStringArray = new const char*[Count()];
    RefRun RRun;
    int lCount = 0;
    RunInitNxtRef(&RRun);
    REF rName = RunNxtRef(&RRun);
    while (RRun._RunPtr)
    {
        pStringArray[lCount++] = reinterpret_cast<const char*>(rName);
        rName = RunNxtRef(&RRun);
    }
    qsort(pStringArray, lCount, sizeof(const char*), QSortAlphaCompare);
    REFTAB::ClearThis();
    for (int a = 0; a != lCount; ++a)
    {
        AddAlways(pStringArray[a]);
        delete[] const_cast<char*>(pStringArray[a]);
    }
    delete[] pStringArray;
}

ALLOCREF::ALLOCREF(unsigned int lRefShift, unsigned int lNrActiveRefs)
{
    m_lRefShift = lRefShift;
    m_lRefAnd = lNrActiveRefs - 1;
    m_pRefStack = new REFTAB(128, 0);
    m_pUsedRefs = new unsigned int[lNrActiveRefs];
    for (unsigned int a = 0; a != lNrActiveRefs; ++a)
        m_pUsedRefs[a] = 1u << m_lRefShift;
    m_lActRefNr = 0;
    m_bCheckLock = true;
}

inline ALLOCREF::~ALLOCREF()
{
    delete[] m_pUsedRefs;
    delete m_pRefStack;
}

REFTAB* ALLOCREF::GetRefStack()
{
    return m_pRefStack;
}

unsigned int* ALLOCREF::GetUsedRefs()
{
    return m_pUsedRefs;
}

void ALLOCREF::SetRefStack(REFTAB* pRefStack)
{
    m_pRefStack->Clear();
    if (pRefStack != 0)
    {
        RefRun RRun;
        pRefStack->RunInitNxtRef(&RRun);
        REF Ref = pRefStack->RunNxtRef(&RRun);
        while (RRun._RunPtr != 0)
        {
            m_pRefStack->Add(Ref);
            Ref = pRefStack->RunNxtRef(&RRun);
        }
    }
}

void ALLOCREF::SetUsedRefs(unsigned int* pUsedRefs, unsigned int lNrUsedRefs)
{
    memcpy(m_pUsedRefs, pUsedRefs, lNrUsedRefs * sizeof(unsigned int));
}

// VC6 folds PrintRef with GetDefaultDLCFiles and GetUsedRefs with GetBufferPtr.
void ALLOCREF::PrintRef(REF Ref)
{
    REH2_UPRINTF("REF %x lo=%d hi=%d\n", Ref, Ref & m_lRefAnd, Ref >> m_lRefShift);
}

bool ALLOCREF::CheckRefActive(REF Ref)
{
    if ((m_pUsedRefs[Ref & m_lRefAnd] & ~m_lRefAnd) != (Ref & ~m_lRefAnd))
        return false;
    return true;
}

unsigned int ALLOCREF::GetNrActiveRefs()
{
    return GetActiveRefs(0);
}

unsigned int ALLOCREF::GetActiveRefs(REFTAB* prtActiveRefs)
{
    if (m_lActRefNr == 0)
    {
        return 0;
    }
    char* pArray = static_cast<char*>(_alloca(m_lActRefNr));
    memset(pArray, 0, m_lActRefNr);
    if (m_pRefStack != 0)
    {
        RefRun RRun;
        m_pRefStack->RunInitNxtRef(&RRun);
        REF Ref = m_pRefStack->RunNxtRef(&RRun);
        while (RRun._RunPtr != 0)
        {
            pArray[(Ref & m_lRefAnd) - 1] = 1;
            Ref = m_pRefStack->RunNxtRef(&RRun);
        }
    }
    unsigned int lNrActiveRefs = 0;
    for (unsigned int a = 0; a != m_lActRefNr; ++a)
    {
        if (pArray[a] == 0)
        {
            if (prtActiveRefs)
                prtActiveRefs->Add((m_pUsedRefs[a] & ~m_lRefAnd) + a);
            ++lNrActiveRefs;
        }
    }
    return lNrActiveRefs;
}

inline void ALLOCREF::CheckDebug()
{
    if (m_bCheckLock && g_pSysInterface->m_refsLocked)
        ModuleDebugBreak();
}

REF ALLOCREF::NewRef()
{
    CheckDebug();
    if (m_pRefStack)
    {
        RefRun RRun;
        m_pRefStack->RunInitNxtRef(&RRun);
        REF Ref = m_pRefStack->RunNxtRef(&RRun);
        while (RRun._RunPtr)
        {
            m_pRefStack->RunDelRef(&RRun);
            --Ref;
            Ref |= m_pUsedRefs[Ref] & ~m_lRefAnd;
            if (Ref & ~m_lRefAnd)
                return Ref;
            REH2_UPRINTF("Ref %x usedup\n", Ref & m_lRefAnd);
            Ref = m_pRefStack->RunNxtRef(&RRun);
        }
    }
    if (m_lActRefNr > m_lRefAnd)
        g_pSysCom->MKeyExit("AllocRefTab too small %d\n", m_lRefAnd + 1);
    return (1u << m_lRefShift) | m_lActRefNr++;
}

bool ALLOCREF::FreeRef(REF Ref)
{
    CheckDebug();
    if ((Ref & ~m_lRefAnd) == 0)
    {
        REH2_UPRINTF("Tried to free non valid ref REF %x", Ref);
        return false;
    }
    if (!CheckRefActive(Ref))
    {
        REH2_UPRINTF("Tried to free unallocated REF %x", Ref);
        PrintRef(Ref);
        return false;
    }

    unsigned int lCount = m_pUsedRefs[Ref & m_lRefAnd] >> m_lRefShift;
    m_pUsedRefs[Ref & m_lRefAnd] = (lCount + 1) << m_lRefShift;
    m_pRefStack->Add((Ref & m_lRefAnd) + 1);
    return true;
}

ZOffsetAlloc::ZOffsetAlloc(unsigned int lStartOffset, unsigned int lEndOffset, unsigned int lMaxNrAllocs)
{
    m_lMaxNrLinks = lMaxNrAllocs;
    m_pLinks = new ZLink[lMaxNrAllocs];
    Reset(lStartOffset, lEndOffset);
}

ZOffsetAlloc::~ZOffsetAlloc()
{
    delete[] m_pLinks;
}

void ZOffsetAlloc::Reset(unsigned int lStartOffset, unsigned int lEndOffset)
{
    m_lNrLinks = 0;
    if (lEndOffset <= lStartOffset)
        ModuleDebugBreak();
    AddFreeSpace(lStartOffset, lEndOffset - lStartOffset);
}

inline void ZOffsetAlloc::CopyLastToCurrent(ZLink* pLink)
{
    ZLink* pLastLink = m_pLinks + --m_lNrLinks;
    pLink->m_lOffset = pLastLink->m_lOffset;
    pLink->m_lSize = pLastLink->m_lSize;
}

inline void ZOffsetAlloc::AddFreeSpace(unsigned int lOffset, unsigned int lSize)
{
    ZLink* pLink = m_pLinks + m_lNrLinks++;
    pLink->m_lOffset = lOffset;
    pLink->m_lSize = lSize;
}

// SLUS reftab.cpp totals the same eight-byte free links used below.
inline int ZOffsetAlloc::GetFreeTotal()
{
    int lTotalFree = 0;
    ZLink* pLink = m_pLinks;
    for (unsigned int a = 0; a != m_lNrLinks; ++pLink, ++a)
        lTotalFree += pLink->m_lSize;
    return lTotalFree;
}

void ZOffsetAlloc::GetFreeList(REFTAB* pFreeList)
{
    ZLink* pLink = m_pLinks;
    for (unsigned int a = 0; a != m_lNrLinks; ++pLink, ++a)
    {
        if (pFreeList->Size() == 1)
        {
            pFreeList->Add(pLink->m_lOffset);
            pFreeList->Add(pLink->m_lSize);
        }
        else
            *pFreeList->Add(pLink->m_lSize) = pLink->m_lOffset;
    }
}

void ZOffsetAlloc::Free(unsigned int lOffset, unsigned int lSize)
{
    unsigned int lHiOffset = lOffset + lSize;
    ZLink* pLink = m_pLinks;
    for (unsigned int a = 0; a != m_lNrLinks; ++pLink, ++a)
    {
        if (pLink->m_lOffset == lHiOffset)
        {
            ZLink* pMergedLink = pLink;
            pMergedLink->m_lOffset -= lSize;
            pMergedLink->m_lSize += lSize;
            while (++a < m_lNrLinks)
            {
                ++pLink;
                if (pLink->m_lSize + pLink->m_lOffset == lOffset)
                {
                    pMergedLink->m_lOffset -= pLink->m_lSize;
                    pMergedLink->m_lSize += pLink->m_lSize;
                    CopyLastToCurrent(pLink);
                    break;
                }
            }
            return;
        }
        if (pLink->m_lSize + pLink->m_lOffset == lOffset)
        {
            ZLink* pMergedLink = pLink;
            pMergedLink->m_lSize += lSize;
            while (++a < m_lNrLinks)
            {
                ++pLink;
                if (pLink->m_lOffset == lHiOffset)
                {
                    pMergedLink->m_lSize += pLink->m_lSize;
                    CopyLastToCurrent(pLink);
                    break;
                }
            }
            return;
        }
    }
    AddFreeSpace(lOffset, lSize);
}

// The three variants take the first exact match. For larger links
// Alloc picks the smallest extent. AllocHi and AllocLow use the
// greatest and least starting offsets respectively.
__forceinline int ZOffsetAlloc::AllocateLink(unsigned int lSize, Selection mode)
{
    ZLink* pLink = m_pLinks;
    ZLink* pBestLink = 0;
    for (unsigned int a = 0; a != m_lNrLinks; ++pLink, ++a)
    {
        if (pLink->m_lSize >= lSize)
        {
            if (pLink->m_lSize == lSize)
            {
                unsigned int lOffset = pLink->m_lOffset;
                CopyLastToCurrent(pLink);
                return lOffset;
            }
            if (!pBestLink ||
                (mode == BestFit && pBestLink->m_lSize > pLink->m_lSize) ||
                (mode == Highest && pBestLink->m_lOffset < pLink->m_lOffset) ||
                (mode == Lowest && pBestLink->m_lOffset > pLink->m_lOffset))
                pBestLink = pLink;
        }
    }
    if (!pBestLink)
        return -1;
    if (mode == Highest)
    {
        pBestLink->m_lSize -= lSize;
        return pBestLink->m_lOffset + pBestLink->m_lSize;
    }
    unsigned int lOffset = pBestLink->m_lOffset;
    pBestLink->m_lOffset += lSize;
    pBestLink->m_lSize -= lSize;
    return lOffset;
}

inline int ZOffsetAlloc::AllocHi(unsigned int lSize)
{
    return AllocateLink(lSize, Highest);
}

inline int ZOffsetAlloc::AllocLow(unsigned int lSize)
{
    return AllocateLink(lSize, Lowest);
}

// Both versions ignore bLargeUseHigh and use best fit.
int ZOffsetAlloc::Alloc(unsigned int lSize, bool bLargeUseHigh)
{
    return AllocateLink(lSize, BestFit);
}

bool ZOffsetAlloc::AllocAbsolute(unsigned int lOffset, unsigned int lSize)
{
    if (!lSize)
        return true;
    ZLink* pLink = m_pLinks;
    for (unsigned int a = 0; a != m_lNrLinks; ++pLink, ++a)
    {
        unsigned int lStart1 = pLink->m_lOffset;
        unsigned int lEnd2 = lStart1 + pLink->m_lSize;
        if (lStart1 <= lOffset && lOffset < lEnd2)
        {
            unsigned int lStart2 = lOffset + lSize;
            if (lStart1 < lOffset)
            {
                pLink->m_lOffset = lStart1;
                pLink->m_lSize = lOffset - lStart1;
                if (lStart2 < lEnd2)
                    AddFreeSpace(lStart2, lEnd2 - lStart2);
            }
            else if (lStart2 < lEnd2)
            {
                pLink->m_lOffset = lStart2;
                pLink->m_lSize = lEnd2 - lStart2;
            }
            else
                CopyLastToCurrent(pLink);
            return true;
        }
    }
    return false;
}

inline bool ZOffsetAlloc::CheckFree(unsigned int lOffset, unsigned int lSize)
{
    if (!lSize)
        return true;
    unsigned int lCount = 0;
    ZLink* pLink = m_pLinks;
    for (unsigned int a = 0; a != m_lNrLinks; ++pLink, ++a)
    {
        unsigned int lStart1 = pLink->m_lOffset;
        unsigned int lEnd2 = lStart1 + pLink->m_lSize;
        if (lStart1 <= lOffset && lOffset < lEnd2)
        {
            unsigned int lStart2 = lOffset + lSize;
            if (lStart2 > lEnd2)
                return false;
            ++lCount;
        }
    }
    return lCount == 1;
}
