#include "engine/geomsbase/zgroup.h"

class ZLanguageVersion : public ZGROUP
{
public:
    ZLanguageVersion(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
        : ZGROUP(info, name, base)
    {
    }
};

__declspec(dllexport) ZGEOMCLASSINFO ZLanguageVersion_ClassInfo("ZLanguageVersion", sizeof(ZLanguageVersion), "ZGROUP",
    0x10042e, 0, 0, ZGEOMAllocator<ZLanguageVersion>::AllocOne);
