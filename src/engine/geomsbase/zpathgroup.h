#ifndef REH2_ZPATHGROUP_H
#define REH2_ZPATHGROUP_H

#include "zgroup.h"

class ZPATHGROUP : public ZGROUP
{
public:
    enum { TypeID = 0x1000de };
    ZPATHGROUP(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZPATHGROUP();
    virtual void ClassInit();
    virtual void CreatePath();
    virtual void RemovePath();

private:
    REFTAB* m_path;
};

#endif
