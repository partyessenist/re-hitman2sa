#include "zstl_glacierallocator.h"
#include "engine/system/module_new.h"

void* zstd::member_glacier_allocator::allocate(size_t n)
{
    return ::operator new(n);
}

void zstd::member_glacier_allocator::deallocate(void* p, size_t n)
{
    ::operator delete(p);
}
