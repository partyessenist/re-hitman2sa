#ifndef REH2_ALLOC_REF_H
#define REH2_ALLOC_REF_H

#include "reftab.h"
#include "engine/system/sysmemnew.h"
#include <new>

#pragma pack(push, 1)
class ALLOCREF
{
public:
    ALLOCREF(unsigned int lRefShift, unsigned int lNrActiveRefs);

    virtual ~ALLOCREF();
    virtual REF NewRef();
    virtual unsigned int GetActiveRefs(REFTAB* prtActiveRefs);
    virtual unsigned int GetNrActiveRefs();
    virtual bool FreeRef(REF Ref);
    virtual bool CheckRefActive(REF Ref);
    virtual void PrintRef(REF Ref);
    virtual REFTAB* GetRefStack();
    virtual unsigned int* GetUsedRefs();
    virtual void SetRefStack(REFTAB* pRefStack);
    virtual void SetUsedRefs(unsigned int* pUsedRefs, unsigned int lNrUsedRefs);

    unsigned int* m_pUsedRefs;
    REFTAB* m_pRefStack;
    unsigned int m_lActRefNr;
    unsigned int m_lRefAnd;
    unsigned int m_lRefShift;
    bool m_bCheckLock;

private:
    void CheckDebug();
};

#pragma pack(pop)
#endif
