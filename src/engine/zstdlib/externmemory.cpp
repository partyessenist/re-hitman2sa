#include "externmemory.h"
#include "engine/system/module_arrays.h"
#include <string.h>

// The Windows XML parser and zlib receive 16-byte aligned allocations. The word before
// the result saves the raw allocation. Reallocation copies the masked size
// two words back, even when the caller supplied a smaller size.
void* GlacierMalloc(unsigned size)
{
    char* raw = new char[size + 16];
    char** p = reinterpret_cast<char**>((reinterpret_cast<unsigned>(raw) + 16) & ~15);
    p[-1] = raw;
    return p;
}

void* GlacierRealloc(void* pMemory, unsigned lNewSize)
{
    void* p0 = GlacierMalloc(lNewSize);
    unsigned lOldSize = ZSysMem::AllocSize(pMemory);
    memmove(p0, pMemory, lOldSize);
    GlacierFree(pMemory);
    return p0;
}

void GlacierFree(void* ptr)
{
    char* r = static_cast<char**>(ptr)[-1];
    delete[] r;
}
