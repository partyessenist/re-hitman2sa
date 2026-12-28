#ifndef REH2_ZSTDOBJ_H
#define REH2_ZSTDOBJ_H

#include "zgeom.h"

// ZSTDOBJ installs its own table after ZGEOM construction at 0x455114.
class ZSTDOBJ : public ZGEOM
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x200002 };

    virtual ~ZSTDOBJ();
    ZSTDOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual eGlobalTreeType GetBoundTreeType();
    virtual bool RequestCustomDraw();
    virtual void DispBound(bool OnOff);
    virtual void Select(bool OnOff);
    virtual bool ChkLineColi(COLI* coli, bool flag);
    virtual void ClassInit();
    virtual void CalcCenSize();
    virtual bool CheckBoxInside(const float* matrix, const float* center, const float* size);
    virtual bool CheckPointInside(const float* point, float margin) const;
};

#endif
