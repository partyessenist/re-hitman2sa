#ifndef REH2_ZEXTCHAROBJ_H
#define REH2_ZEXTCHAROBJ_H

#include "engine/zwindows/interface.h"

class ZExtCharObj : public ZCHAROBJ
{
public:
    ZExtCharObj(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
        : ZCHAROBJ(info, name, base) {}
};

#endif
