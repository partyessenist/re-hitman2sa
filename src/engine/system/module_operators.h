#ifndef REH2_MODULE_OPERATORS_H
#define REH2_MODULE_OPERATORS_H

#include "engine/system/sysmem_import.h"

// VC6 accepts file-local allocation operators. The engine modules
// import the allocator pointer even when linked into the executable.
#ifndef REH2_RENDER_D3D
static
#endif
#ifdef REH2_INLINE_MODULE_OPERATORS
inline
#endif
void* __cdecl operator new(unsigned int size)
{
    return allocateMemory(size);
}

#include "module_delete.h"

#endif
