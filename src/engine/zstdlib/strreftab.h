#ifndef REH2_STRREFTAB_H
#define REH2_STRREFTAB_H

#include "reftab.h"
#include "engine/system/sysmemnew.h"

class STRREFTAB : public REFTAB
{
public:
    STRREFTAB(int RefsPrBlk, int Exsize);
    virtual ~STRREFTAB();
    virtual void Clear();
    virtual void ClearThis();
    virtual void PrintStatus();
    virtual void RunDelRef(RefRun* RRun);
    virtual REF* FindStr(const char* Str);
    virtual REF* AddStr(const char* Str);
    virtual REF* AddAlways(const char* Str);
    virtual void RemoveStr(const char* Str);
    virtual bool Exists(const char* Str);
    virtual void Sort();
};

#endif
