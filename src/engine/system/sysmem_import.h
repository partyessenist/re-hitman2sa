#ifndef REH2_SYSMEM_IMPORT_H
#define REH2_SYSMEM_IMPORT_H

#include "sysmemnew.h"
#include <malloc.h>

// Engine modules import g_pSysMem, including the copies linked into the
// executable. The same allocation helper in sysmemnew.cpp reads the
// global directly. The caller selects the view through sysmemnew.h.
// Provisional name for the shared fastcall helper at 0x5b30f0.
inline void* __fastcall allocateMemory(unsigned int size)
{
    ZSysMem* allocator = g_pSysMem;
    if (allocator)
        return allocator->New(size);
    void* memory = malloc(size & 0x1fffffff);
    return memory;
}

// VC6 can keep this as a separate fastcall helper in larger callers.
inline void __fastcall ModuleFree(void* pointer)
{
    if (g_pSysMem != 0)
    {
        g_pSysMem->Delete(pointer);
        return;
    }
    free(pointer);
}

#endif
