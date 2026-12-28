#ifndef REH2_REF_TAB_H
#define REH2_REF_TAB_H

#include "engine/ref.h"

// Shared by the reference allocator and game serialization.
// reftab.h, SLUS type 375. The block payload follows these four words.
struct TabBlk
{
    TabBlk* _Prev;
    TabBlk* _Next;
    int _Cou;
    int _Pad;
};

struct PrevNext;
struct RefRun
{
    // SLUS type 382 names a TabBlk pointer. The LINKREFTAB methods
    // use this same slot as a PrevNext pointer on Windows.
    union
    {
        TabBlk* _RunPtr;
        PrevNext* link;
    };
    // LINKREFTAB stores its traversal direction in _RunCou.
    int _RunCou;
    int _RunDir;
};

class REFTAB
{
    friend class PRIOREFTAB;
public:
    REFTAB(int pPoolSize = 8, int pUserData = 0);

    virtual ~REFTAB();
    virtual REF* Add(REF Ref);
    virtual REF* AddUnique(REF Ref);
    virtual void Clear();
    virtual void ClearThis();
    virtual int Count() const;
    virtual unsigned int Size();
    virtual unsigned int PoolSize();
    virtual void DelRefPtr(REF* RefPtr);
    // VC6 emits overloaded virtuals in reverse declaration order.
    virtual int Exists(REF RemRef);
    virtual int Exists(REF* RemRef);
    virtual REF* Find(REF RemRef);
    virtual REF GetRefNr(int lRefNo);
    virtual REF* GetRefPtrNr(int lRefNo);
    virtual void PrintStatus();
    virtual void Remove(REF RemRef);
    virtual bool RemoveIfExists(REF RemRef);
    virtual void RunDelRef(RefRun* RRun);
    virtual void RunInitNxtRef(RefRun* RRun);
    virtual void RunInitPrevRef(RefRun* RRun);
    virtual REF RunNxtRef(RefRun* RRun);
    virtual REF* RunNxtRefPtr(RefRun* RRun);
    virtual REF RunPrevRef(RefRun* RRun);
    virtual REF* RunPrevRefPtr(RefRun* RRun);
    int GetRefsPrBlk() const { return m_lRefsPrBlk & 0x7fffffff; }

protected:
    virtual REF* RunToRefPtr(RefRun* RRun);
    virtual void DeleteBlock(TabBlk* pTabBlk);
    virtual TabBlk* NewBlock();

public:
    TabBlk* TabFirstPtr;
    TabBlk* TabBlockPtr;

protected:
    int m_lRefsPrBlk;
    int BlkSize;
    int EleCount;
    int EleSize;
};

class PRIOREFTAB : public REFTAB
{
public:
    PRIOREFTAB(int RefsPrBlk, int Exsize);
    virtual ~PRIOREFTAB();
    virtual void AddPrio(unsigned int Ref, int Prio);
    virtual void PrintStatus();
    virtual void Sort();

private:
    int LoPrio;
    int HiPrio;
};

class EQUREFTAB : public REFTAB
{
public:
    EQUREFTAB(int RefsPrBlk, int Exsize);
    virtual ~EQUREFTAB();
    virtual REF* FindEqu(int CheckNr);
    virtual void AddEqu(REF Ref, int UniqueNr);
    virtual void PrintStatus();
};

class REFTAB32 : public REFTAB
{
public:
    REFTAB32(int pPoolSize, int pUserData);
    REFTAB32();
    virtual ~REFTAB32();
    virtual void DeleteBlock(TabBlk* pTabBlk);
    virtual TabBlk* NewBlock();

protected:
    char m_FirstTab[sizeof(TabBlk) + 32 * sizeof(unsigned int)];
};

struct PrevNext
{
    PrevNext* Prev;
    PrevNext* Next;
};

struct LinkSortTimePrioStruct
{
    float fTime;
    float fPrio;
};

class LINKREFTAB : public REFTAB
{
public:
    LINKREFTAB(int RefsPrBlk, int Exsize);
    virtual ~LINKREFTAB();
    virtual REF* Add(REF Ref);
    virtual void Clear();
    virtual void ClearThis();
    virtual int Count() const;
    virtual void DelRefPtr(REF* RefPtr);
    virtual REF GetRefNr(int lRefNo);
    virtual REF* GetRefPtrNr(int lRefNo);
    virtual void PrintStatus();
    virtual void RunDelRef(RefRun* RRun);
    virtual void RunInitNxtRef(RefRun* RRun);
    virtual void RunInitPrevRef(RefRun* RRun);
    virtual REF* RunNxtRefPtr(RefRun* RRun);
    virtual REF* RunPrevRefPtr(RefRun* RRun);

protected:
    virtual REF* RunToRefPtr(RefRun* RRun);

public:
    virtual REF* AddStart(REF Ref);
    virtual REF* AddEnd(REF Ref);
    virtual REF* InsertBefore(REF* pBeforeRef, REF Ref);
    virtual REF* GetPrevRefPtr(REF* pRef);
    virtual REF* GetNextRefPtr(REF* pRef);

protected:
    PrevNext* First;
    PrevNext* Last;
    REFTAB* FreeStack;

private:
    REF* AllocateSlot(REF Ref);
};

class LINKSORTREFTAB : public LINKREFTAB
{
public:
    LINKSORTREFTAB(int RefsPrBlk, int Exsize);
    virtual ~LINKSORTREFTAB();
    virtual void Clear();
    virtual void ClearThis();
    virtual void DelRefPtr(REF* RefPtr);
    virtual void RunDelRef(RefRun* RRun);
    virtual void PrintStatus();
    virtual REF* AddSort(REF Ref, float fSortNr, int lBeforeAfter);
    virtual float GetSort(REF* pRef);
    virtual void SetSortNr(REF* pRef, float fSortNr);

    REF* m_pLastAddSort;
};

class LINKSORTTIMEPRIOREFTAB : public LINKREFTAB
{
public:
    LINKSORTTIMEPRIOREFTAB(int RefsPrBlk, int Exsize);
    virtual ~LINKSORTTIMEPRIOREFTAB();
    virtual REF* AddSort(REF Ref, float fTime, float fPrio);
    virtual LinkSortTimePrioStruct* GetSort(REF* pRef);
    virtual void SetTimeAndPrio(REF* pRef, float fTime, float fPrio);
    virtual void SetTime(REF* pRef, float fTime);
    virtual void SetPrio(REF* pRef, float fPrio);
};

#endif
