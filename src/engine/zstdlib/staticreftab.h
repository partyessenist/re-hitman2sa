#ifndef REH2_STATICREFTAB_H
#define REH2_STATICREFTAB_H

#include "reftab.h"

class STATICREFTAB : public REFTAB
{
public:
    STATICREFTAB(int RefsPrBlk, int Exsize);
    virtual ~STATICREFTAB();
    virtual REF* Add(REF Ref);
    virtual REF* AddUnique(REF Ref);
    virtual void Clear();
    virtual void ClearThis();
    virtual int Count() const;
    virtual void DelRefPtr(REF* pRef);
    using REFTAB::Exists;
    virtual int Exists(REF Ref);
    virtual REF* Find(REF Ref);
    virtual REF GetRefNr(int lRefNo);
    virtual REF* GetRefPtrNr(int lRefNo);
    virtual void PrintStatus();
    virtual void Remove(REF Ref);
    virtual bool RemoveIfExists(REF Ref);
    virtual void RunDelRef(RefRun* RRun);
    virtual void RunInitNxtRef(RefRun* RRun);
    virtual void RunInitPrevRef(RefRun* RRun);
    virtual REF RunNxtRef(RefRun* RRun);
    virtual REF* RunNxtRefPtr(RefRun* RRun);
    virtual REF RunPrevRef(RefRun* RRun);
    virtual REF* RunPrevRefPtr(RefRun* RRun);

protected:
    REFTAB* m_pFreeStack;
};

#endif
