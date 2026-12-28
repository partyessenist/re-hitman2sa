#ifndef REH2_MODULE_ARRAYS_H
#define REH2_MODULE_ARRAYS_H

#include "engine/system/sysmem_import.h"

// Shared VC6 array allocation profile. The direct delete branch preserves
// both MYSTR assignments. Calling ModuleFree here changes what VC6 inlines.
static inline void* operator new[](unsigned int size)
{
    return allocateMemory(size);
}

static inline void operator delete[](void* pointer)
{
    if (g_pSysMem)
        g_pSysMem->Delete(pointer);
    else
        free(pointer);
}

#endif
