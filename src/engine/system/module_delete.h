#ifndef REH2_MODULE_DELETE_H
#define REH2_MODULE_DELETE_H

#include "engine/system/sysmem_import.h"

static
#ifdef REH2_INLINE_MODULE_OPERATORS
inline
#endif
void __cdecl operator delete(void* pointer)
{
    ModuleFree(pointer);
}

#endif
