#include "engine/zwindows/zextcharobj.h"

__declspec(dllexport) ZGEOMCLASSINFO ZExtCharObj_ClassInfo("ZExtCharObj", sizeof(ZExtCharObj), "ZCHAROBJ", 0x200039, 0, 0,
    ZGEOMAllocator<ZExtCharObj>::AllocOne);
